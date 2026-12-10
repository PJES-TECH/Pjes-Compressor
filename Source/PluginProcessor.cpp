#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
float dbToGain(float db) noexcept { return std::pow(10.0f, db / 20.0f); }
float gainToDb(float gain) noexcept { return 20.0f * std::log10(std::max(gain, 1.0e-8f)); }
}

PjesCompAudioProcessor::PjesCompAudioProcessor()
    : AudioProcessor(BusesProperties()
#if ! JucePlugin_IsMidiEffect
#if ! JucePlugin_IsSynth
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withInput("Sidechain", juce::AudioChannelSet::stereo(), true)
#endif
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)
#endif
      ),
      parameters(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    rawParameters = {
        parameters.getRawParameterValue("input"),
        parameters.getRawParameterValue("threshold"),
        parameters.getRawParameterValue("ratio"),
        parameters.getRawParameterValue("attack"),
        parameters.getRawParameterValue("release"),
        parameters.getRawParameterValue("makeup"),
        parameters.getRawParameterValue("output"),
        parameters.getRawParameterValue("mix"),
        parameters.getRawParameterValue("scHp"),
        parameters.getRawParameterValue("bypass"),
        parameters.getRawParameterValue("autoGain"),
        parameters.getRawParameterValue("noise"),
        parameters.getRawParameterValue("extSC"),
        parameters.getRawParameterValue("scListen"),
        parameters.getRawParameterValue("oversampling")
    };
}

juce::AudioProcessorValueTreeState::ParameterLayout PjesCompAudioProcessor::createParameterLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto f = [&p](const char* id, const char* name, float lo, float hi, float def, float step = 0.0f)
    {
        p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { id, 1 }, name,
            NormalisableRange<float>(lo, hi, step), def));
    };
    f("input", "Input", -24.0f, 24.0f, 0.0f, 0.1f);
    f("threshold", "Threshold", -60.0f, 0.0f, -18.0f, 0.1f);
    f("ratio", "Ratio", 1.0f, 20.0f, 3.0f, 0.1f);
    f("attack", "Attack", 0.1f, 200.0f, 10.0f, 0.1f);
    f("release", "Release", 10.0f, 2000.0f, 300.0f, 1.0f);
    f("makeup", "Makeup", -12.0f, 24.0f, 0.0f, 0.1f);
    f("output", "Output", -24.0f, 24.0f, 0.0f, 0.1f);
    f("mix", "Mix", 0.0f, 100.0f, 100.0f, 0.1f);
    f("scHp", "SC HP", 0.0f, 500.0f, 0.0f, 1.0f);
    p.push_back(std::make_unique<AudioParameterBool>(ParameterID { "bypass", 1 }, "Bypass", false));
    p.push_back(std::make_unique<AudioParameterBool>(ParameterID { "autoGain", 1 }, "Auto Gain", false));
    p.push_back(std::make_unique<AudioParameterBool>(ParameterID { "noise", 1 }, "Analog Noise", false));
    p.push_back(std::make_unique<AudioParameterBool>(ParameterID { "extSC", 1 }, "Ext SC", false));
    p.push_back(std::make_unique<AudioParameterBool>(ParameterID { "scListen", 1 }, "SC Listen", false));
    p.push_back(std::make_unique<AudioParameterChoice>(ParameterID { "oversampling", 1 }, "Oversampling",
        StringArray { "Off", "2x", "4x" }, 0));
    return { p.begin(), p.end() };
}

float PjesCompAudioProcessor::value(ParameterIndex index) const noexcept
{
    const auto* parameter = rawParameters[static_cast<size_t>(index)];
    return parameter != nullptr ? parameter->load(std::memory_order_relaxed) : 0.0f;
}

void PjesCompAudioProcessor::prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock)
{
    currentSampleRate = sampleRate;
    maximumBlockSize = juce::jmax(1, maximumExpectedSamplesPerBlock);
    saturationScratch.setSize(2, maximumBlockSize, false, false, true);
    dryScratch.setSize(2, maximumBlockSize, false, false, true);
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(maximumBlockSize);
    spec.numChannels = 2;
    dryDelay.prepare(spec);
    dryDelay.reset();
    dryDelay.setDelay(0.0f);
    oversampling2x.reset(); oversampling4x.reset();
    oversampling2x.initProcessing(static_cast<size_t>(maximumBlockSize));
    oversampling4x.initProcessing(static_cast<size_t>(maximumBlockSize));
    const auto smooth = [sampleRate](Smoother& s, float initial, double seconds)
    { s.reset(sampleRate, seconds); s.setCurrentAndTargetValue(initial); };
    smooth(inputGain, value(ParameterIndex::input), 0.02); smooth(outputGain, value(ParameterIndex::output), 0.02);
    smooth(makeupGain, value(ParameterIndex::makeup), 0.02); smooth(threshold, value(ParameterIndex::threshold), 0.02);
    smooth(ratio, value(ParameterIndex::ratio), 0.02); smooth(attackMs, value(ParameterIndex::attack), 0.02);
    smooth(releaseMs, value(ParameterIndex::release), 0.02); smooth(mix, value(ParameterIndex::mix), 0.02);
    smooth(scHz, value(ParameterIndex::sidechainHighPass), 0.03);
    smooth(bypassBlend, value(ParameterIndex::bypass) ? 0.0f : 1.0f, 0.02);
    hpState = {}; envelopeState = {}; previousGrDb = 0.0f; noiseFilterState = 0.0f;
    activeOversampling = juce::jlimit(0, 2, juce::roundToInt(value(ParameterIndex::oversampling)));
    const float latency = activeOversampling == 1 ? oversampling2x.getLatencyInSamples()
                          : activeOversampling == 2 ? oversampling4x.getLatencyInSamples() : 0.0f;
    const int reportedLatency = juce::roundToInt(latency);
    dryDelay.setDelay(static_cast<float>(reportedLatency));
    setLatencySamples(reportedLatency);
}

void PjesCompAudioProcessor::releaseResources() {}

bool PjesCompAudioProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
    if (l.getMainInputChannelSet() != juce::AudioChannelSet::stereo()
        || l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    if (l.inputBuses.size() > 1 && !l.inputBuses[1].isDisabled()
        && l.inputBuses[1] != juce::AudioChannelSet::stereo()) return false;
    return true;
}

void PjesCompAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    auto mainIn = getBusBuffer(buffer, true, 0);
    auto mainOut = getBusBuffer(buffer, false, 0);
    auto* sidechainBus = getBus(true, 1);
    const bool extEnabled = value(ParameterIndex::externalSidechain) > 0.5f
                         && sidechainBus != nullptr
                         && !sidechainBus->getCurrentLayout().isDisabled();
    auto side = extEnabled ? getBusBuffer(buffer, true, 1) : mainIn;
    const int osMode = juce::jlimit(0, 2, juce::roundToInt(value(ParameterIndex::oversampling)));
    if (osMode != activeOversampling)
    {
        activeOversampling = osMode;
        const float latency = osMode == 1 ? oversampling2x.getLatencyInSamples()
                              : osMode == 2 ? oversampling4x.getLatencyInSamples() : 0.0f;
        const int reportedLatency = juce::roundToInt(latency);
        dryDelay.setDelay(static_cast<float>(reportedLatency));
        setLatencySamples(reportedLatency);
    }

    inputGain.setTargetValue(value(ParameterIndex::input));
    outputGain.setTargetValue(value(ParameterIndex::output));
    makeupGain.setTargetValue(value(ParameterIndex::makeup));
    threshold.setTargetValue(value(ParameterIndex::threshold));
    ratio.setTargetValue(value(ParameterIndex::ratio));
    attackMs.setTargetValue(value(ParameterIndex::attack));
    releaseMs.setTargetValue(value(ParameterIndex::release));
    mix.setTargetValue(value(ParameterIndex::mix));
    scHz.setTargetValue(value(ParameterIndex::sidechainHighPass));
    bypassBlend.setTargetValue(value(ParameterIndex::bypass) > 0.5f ? 0.0f : 1.0f);

    float peakIn[2] {}, peakOut[2] {}, grSum = 0.0f;
    const bool listen = value(ParameterIndex::sidechainListen) > 0.5f;
    const bool noiseEnabled = value(ParameterIndex::noise) > 0.5f;
    const bool autoGain = value(ParameterIndex::autoGain) > 0.5f;
    for (int blockStart = 0; blockStart < n; blockStart += maximumBlockSize)
    {
        const int blockSamples = juce::jmin(maximumBlockSize, n - blockStart);
        for (int ch = 0; ch < 2; ++ch)
            dryScratch.copyFrom(ch, 0, mainIn, ch, blockStart, blockSamples);

        for (int i = 0; i < blockSamples; ++i)
        {
            const int sample = blockStart + i;
            const float inDb = inputGain.getNextValue();
            const float outDb = outputGain.getNextValue();
            const float makeupDb = makeupGain.getNextValue();
            const float th = threshold.getNextValue();
            const float rat = juce::jmax(1.0f, ratio.getNextValue());
            const float atk = attackMs.getNextValue();
            const float rel = releaseMs.getNextValue();
            const float hp = scHz.getNextValue();
            const float hpAlpha = hp <= 0.1f ? 0.0f
                : std::exp(-2.0f * juce::MathConstants<float>::pi * hp / static_cast<float>(currentSampleRate));
            const float rmsCoefficient = std::exp(-1.0f / (static_cast<float>(currentSampleRate) * 0.01f));
            const float input[2] { mainIn.getSample(0, sample), mainIn.getSample(1, sample) };
            float detector[2] {}, pre[2] {};

            for (int ch = 0; ch < 2; ++ch)
            {
                const float detectorInput = extEnabled
                    ? side.getSample(juce::jmin(ch, side.getNumChannels() - 1), sample)
                    : input[ch] * dbToGain(inDb);
                const float filtered = hp <= 0.1f ? detectorInput
                    : detectorInput - hpState[static_cast<size_t>(ch)];
                if (hp <= 0.1f)
                    hpState[static_cast<size_t>(ch)] = detectorInput;
                else
                    hpState[static_cast<size_t>(ch)] = detectorInput - filtered * hpAlpha;
                detector[ch] = filtered;
                envelopeState[static_cast<size_t>(ch)] = rmsCoefficient * envelopeState[static_cast<size_t>(ch)]
                    + (1.0f - rmsCoefficient) * filtered * filtered;
                pre[ch] = input[ch] * dbToGain(inDb);
                peakIn[ch] = juce::jmax(peakIn[ch], std::abs(pre[ch]));
            }

            const float rms = std::sqrt(0.5f * (envelopeState[0] + envelopeState[1]));
            const float peak = juce::jmax(std::abs(detector[0]), std::abs(detector[1]));
            const float levelDb = gainToDb(0.75f * rms + 0.25f * peak);
            const float over = levelDb - th;
            float targetGr = 0.0f;
            constexpr float knee = 6.0f;
            if (over > knee * 0.5f)
                targetGr = (th + over / rat) - levelDb;
            else if (over > -knee * 0.5f)
            {
                const float k = over + knee * 0.5f;
                targetGr = -(1.0f - 1.0f / rat) * k * k / (2.0f * knee);
            }

            const float coefficient = std::exp(-1.0f / (static_cast<float>(currentSampleRate)
                * (targetGr < previousGrDb ? atk : rel) * 0.001f));
            previousGrDb = targetGr + coefficient * (previousGrDb - targetGr);
            grSum += -previousGrDb;
            const float autoDb = autoGain ? juce::jmin(12.0f, -previousGrDb * 0.35f) : 0.0f;
            const float appliedGain = dbToGain(previousGrDb + makeupDb + outDb + autoDb);

            for (int ch = 0; ch < 2; ++ch)
            {
                float processed = listen ? detector[ch] : pre[ch] * appliedGain;
                if (noiseEnabled && !listen)
                {
                    noiseState ^= noiseState << 13;
                    noiseState ^= noiseState >> 17;
                    noiseState ^= noiseState << 5;
                    const float noise = static_cast<float>(noiseState >> 8) * (1.0f / 16777215.0f);
                    noiseFilterState += 0.015f * (noise * 2.0f - 1.0f - noiseFilterState);
                    processed += noiseFilterState * 0.000012f;
                }
                mainOut.setSample(ch, sample, processed);
            }
        }

        for (int ch = 0; ch < 2; ++ch)
            saturationScratch.copyFrom(ch, 0, mainOut, ch, blockStart, blockSamples);

        juce::dsp::AudioBlock<float> block(saturationScratch);
        auto active = block.getSubBlock(0, static_cast<size_t>(blockSamples));
        if (osMode > 0)
        {
            auto up = osMode == 1 ? oversampling2x.processSamplesUp(active)
                                  : oversampling4x.processSamplesUp(active);
            for (size_t ch = 0; ch < up.getNumChannels(); ++ch)
                for (size_t i = 0; i < up.getNumSamples(); ++i)
                {
                    const float x = up.getSample(ch, i);
                    up.setSample(ch, i, std::tanh(x * 0.25f) / std::tanh(0.25f));
                }
            if (osMode == 1)
                oversampling2x.processSamplesDown(active);
            else
                oversampling4x.processSamplesDown(active);

            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < blockSamples; ++i)
                    mainOut.setSample(ch, blockStart + i,
                        active.getSample(static_cast<size_t>(ch), static_cast<size_t>(i)));
        }
        else
        {
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < blockSamples; ++i)
                {
                    const float x = mainOut.getSample(ch, blockStart + i);
                    mainOut.setSample(ch, blockStart + i, std::tanh(x * 0.25f) / std::tanh(0.25f));
                }
        }

        for (int i = 0; i < blockSamples; ++i)
        {
            const int sample = blockStart + i;
            const float wet = listen ? 1.0f : mix.getNextValue() * 0.01f;
            const float bypass = bypassBlend.getNextValue();
            for (int ch = 0; ch < 2; ++ch)
            {
                dryDelay.pushSample(ch, dryScratch.getSample(ch, i));
                const float dry = dryDelay.popSample(ch);
                const float processed = mainOut.getSample(ch, sample);
                const float mixed = dry * (1.0f - wet) + processed * wet;
                const float result = dry + (mixed - dry) * bypass;
                mainOut.setSample(ch, sample, result);
                peakOut[ch] = juce::jmax(peakOut[ch], std::abs(result));
            }
        }
    }

    inputPeakL.store(peakIn[0], std::memory_order_relaxed); inputPeakR.store(peakIn[1], std::memory_order_relaxed);
    outputPeakL.store(peakOut[0], std::memory_order_relaxed); outputPeakR.store(peakOut[1], std::memory_order_relaxed);
    gainReductionDb.store(n > 0 ? grSum / static_cast<float>(n) : 0.0f, std::memory_order_relaxed);
}

juce::AudioProcessorEditor* PjesCompAudioProcessor::createEditor() { return new PjesCompAudioProcessorEditor(*this); }
void PjesCompAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    if (auto xml = parameters.copyState().createXml()) copyXmlToBinary(*xml, dest);
}
void PjesCompAudioProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size); xml != nullptr && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PjesCompAudioProcessor(); }
