#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
constexpr float dbToGain(float db) noexcept { return std::pow(10.0f, db / 20.0f); }
constexpr float gainToDb(float gain) noexcept { return 20.0f * std::log10(std::max(gain, 1.0e-8f)); }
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

float PjesCompAudioProcessor::value(const char* id) const noexcept
{
    if (auto* v = parameters.getRawParameterValue(id)) return v->load(std::memory_order_relaxed);
    return 0.0f;
}

void PjesCompAudioProcessor::prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock)
{
    currentSampleRate = sampleRate;
    saturationScratch.setSize(2, maximumExpectedSamplesPerBlock, false, false, true);
    oversampling2x.reset(); oversampling4x.reset();
    oversampling2x.initProcessing(static_cast<size_t>(maximumExpectedSamplesPerBlock));
    oversampling4x.initProcessing(static_cast<size_t>(maximumExpectedSamplesPerBlock));
    const auto smooth = [sampleRate](Smoother& s, float initial, double seconds)
    { s.reset(sampleRate, seconds); s.setCurrentAndTargetValue(initial); };
    smooth(inputGain, value("input"), 0.02); smooth(outputGain, value("output"), 0.02);
    smooth(makeupGain, value("makeup"), 0.02); smooth(threshold, value("threshold"), 0.02);
    smooth(ratio, value("ratio"), 0.02); smooth(attackMs, value("attack"), 0.02);
    smooth(releaseMs, value("release"), 0.02); smooth(mix, value("mix"), 0.02);
    smooth(scHz, value("scHp"), 0.03); smooth(bypassBlend, value("bypass") ? 0.0f : 1.0f, 0.02);
    hpState = {}; envelopeState = {}; previousGrDb = 0.0f; activeOversampling = -1;
    setLatencySamples(0);
}

void PjesCompAudioProcessor::releaseResources() {}

bool PjesCompAudioProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
    if (l.getMainInputChannelSet() != juce::AudioChannelSet::stereo()
        || l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    if (l.inputBuses.size() > 1 && !l.getChannelSet(true, 1).isDisabled()
        && l.getChannelSet(true, 1) != juce::AudioChannelSet::stereo()) return false;
    return true;
}

void PjesCompAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    auto mainIn = getBusBuffer(buffer, true, 0);
    auto mainOut = getBusBuffer(buffer, false, 0);
    const bool extEnabled = value("extSC") > 0.5f && getBusCount(true) > 1
                         && !getChannelSet(true, 1).isDisabled();
    auto side = extEnabled ? getBusBuffer(buffer, true, 1) : mainIn;
    const int osMode = juce::jlimit(0, 2, juce::roundToInt(value("oversampling")));
    if (osMode != activeOversampling)
    {
        activeOversampling = osMode;
        const float latency = osMode == 1 ? oversampling2x.getLatencyInSamples()
                              : osMode == 2 ? oversampling4x.getLatencyInSamples() : 0.0f;
        setLatencySamples(juce::roundToInt(latency));
    }

    inputGain.setTargetValue(value("input")); outputGain.setTargetValue(value("output"));
    makeupGain.setTargetValue(value("makeup")); threshold.setTargetValue(value("threshold"));
    ratio.setTargetValue(value("ratio")); attackMs.setTargetValue(value("attack"));
    releaseMs.setTargetValue(value("release")); mix.setTargetValue(value("mix")); scHz.setTargetValue(value("scHp"));
    bypassBlend.setTargetValue(value("bypass") > 0.5f ? 0.0f : 1.0f);

    float peakIn[2] {}, peakOut[2] {}, grSum = 0.0f;
    const bool listen = value("scListen") > 0.5f;
    const bool noiseEnabled = value("noise") > 0.5f;
    const bool autoGain = value("autoGain") > 0.5f;
    juce::Random random;

    for (int i = 0; i < n; ++i)
    {
        const float inDb = inputGain.getNextValue(), outDb = outputGain.getNextValue();
        const float makeupDb = makeupGain.getNextValue(), th = threshold.getNextValue();
        const float rat = juce::jmax(1.0f, ratio.getNextValue());
        const float atk = attackMs.getNextValue(), rel = releaseMs.getNextValue();
        const float wet = mix.getNextValue() * 0.01f, bypass = bypassBlend.getNextValue();
        const float hp = scHz.getNextValue();
        const float hpAlpha = hp <= 0.1f ? 0.0f : std::exp(-2.0f * juce::MathConstants<float>::pi * hp / static_cast<float>(currentSampleRate));
        float detector[2] {}, pre[2] {}, dry[2] {};

        for (int ch = 0; ch < 2; ++ch)
        {
            const float x = mainIn.getSample(ch, i);
            dry[ch] = x;
            const float sc = side.getSample(juce::jmin(ch, side.getNumChannels() - 1), i);
            const float filtered = hp <= 0.1f ? sc : sc - hpState[static_cast<size_t>(ch)];
            if (hp > 0.1f) hpState[static_cast<size_t>(ch)] = sc - filtered * hpAlpha;
            detector[ch] = filtered;
            pre[ch] = x * dbToGain(inDb);
            peakIn[ch] = juce::jmax(peakIn[ch], std::abs(pre[ch]));
        }
        const float rms = std::sqrt(0.5f * (detector[0] * detector[0] + detector[1] * detector[1]));
        const float peak = juce::jmax(std::abs(detector[0]), std::abs(detector[1]));
        const float levelDb = gainToDb(0.75f * rms + 0.25f * peak);
        const float over = levelDb - th;
        float targetGr = 0.0f;
        constexpr float knee = 6.0f;
        if (over > knee * 0.5f) targetGr = (th + over / rat) - levelDb;
        else if (over > -knee * 0.5f)
        {
            const float k = over + knee * 0.5f;
            targetGr = -(1.0f - 1.0f / rat) * k * k / (2.0f * knee);
        }
        const float coefficient = std::exp(-1.0f / (static_cast<float>(currentSampleRate) * (targetGr < previousGrDb ? atk : rel) * 0.001f));
        previousGrDb = targetGr + coefficient * (previousGrDb - targetGr);
        grSum += -previousGrDb;
        const float autoDb = autoGain ? juce::jmin(12.0f, -previousGrDb * 0.35f) : 0.0f;
        const float appliedGain = dbToGain(previousGrDb + makeupDb + outDb + autoDb);
        for (int ch = 0; ch < 2; ++ch)
        {
            float processed = (listen ? detector[ch] : pre[ch] * appliedGain);
            if (noiseEnabled && !listen) processed += (random.nextFloat() * 2.0f - 1.0f) * 0.000012f;
            processed = dry[ch] * (1.0f - wet) + processed * wet;
            const float result = dry[ch] + (processed - dry[ch]) * bypass;
            mainOut.setSample(ch, i, result);
        }
    }

    // Nonlinear output stage is run at the selected oversampling rate; all scratch and
    // oversampling storage is allocated in prepareToPlay, never in the callback.
    if (osMode > 0 && n > 0)
    {
        for (int ch = 0; ch < 2; ++ch) saturationScratch.copyFrom(ch, 0, mainOut, ch, 0, n);
        juce::dsp::AudioBlock<float> block(saturationScratch);
        auto active = block.getSubBlock(0, static_cast<size_t>(n));
        auto up = osMode == 1 ? oversampling2x.processSamplesUp(active) : oversampling4x.processSamplesUp(active);
        for (size_t ch = 0; ch < up.getNumChannels(); ++ch)
            for (size_t i = 0; i < up.getNumSamples(); ++i)
            {
                const float x = up.getSample(ch, i);
                up.setSample(ch, i, std::tanh(x * 1.15f) / std::tanh(1.15f));
            }
        auto down = osMode == 1 ? oversampling2x.processSamplesDown(active) : oversampling4x.processSamplesDown(active);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < n; ++i) mainOut.setSample(ch, i, down.getSample(static_cast<size_t>(ch), static_cast<size_t>(i)));
    }

    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < n; ++i) peakOut[ch] = juce::jmax(peakOut[ch], std::abs(mainOut.getSample(ch, i)));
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
