#pragma once
#include <JuceHeader.h>
#include <array>
#include <cstdint>

class PjesCompAudioProcessor final : public juce::AudioProcessor
{
public:
    PjesCompAudioProcessor();
    ~PjesCompAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "PJES COMP 1217"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    std::atomic<float> inputPeakL { 0.0f }, inputPeakR { 0.0f };
    std::atomic<float> outputPeakL { 0.0f }, outputPeakR { 0.0f };
    std::atomic<float> gainReductionDb { 0.0f };
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    enum class ParameterIndex : size_t
    {
        input, threshold, ratio, attack, release, makeup, output, mix, sidechainHighPass,
        bypass, autoGain, noise, externalSidechain, sidechainListen, oversampling, count
    };
    using Smoother = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;
    std::array<std::atomic<float>*, static_cast<size_t>(ParameterIndex::count)> rawParameters {};
    Smoother inputGain, outputGain, makeupGain, threshold, ratio, attackMs, releaseMs, mix, scHz;
    Smoother bypassBlend;
    juce::dsp::Oversampling<float> oversampling2x { 2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true };
    juce::dsp::Oversampling<float> oversampling4x { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true };
    juce::AudioBuffer<float> saturationScratch;
    juce::AudioBuffer<float> dryScratch;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> dryDelay { 4096 };
    std::array<float, 2> hpState {}, envelopeState {};
    int activeOversampling = -1;
    int maximumBlockSize = 1;
    double currentSampleRate = 44100.0;
    float previousGrDb = 0.0f;
    float noiseFilterState = 0.0f;
    std::uint32_t noiseState = 0x6d2b79f5u;

    float value(ParameterIndex index) const noexcept;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PjesCompAudioProcessor)
};
