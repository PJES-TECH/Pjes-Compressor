#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "LookAndFeel.h"

class PjesCompAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PjesCompAudioProcessorEditor(PjesCompAudioProcessor&);
    ~PjesCompAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    PjesCompAudioProcessor& processor;
    PjesLookAndFeel look;
    juce::ComboBox presetBox, oversamplingBox;
    juce::TextButton saveButton { "Save" };
    std::array<juce::TextButton, 6> categoryButtons;
    std::array<juce::String, 6> categories { "VOCAL", "DRUMS", "GUITAR", "AFROBEAT", "PIANO", "SYNTH" };
    std::array<juce::Slider, 8> knobs;
    juce::Slider scSlider;
    std::array<juce::Label, 9> labels;
    std::array<std::unique_ptr<SliderAttachment>, 9> sliderAttachments;
    std::array<juce::ToggleButton, 5> toggles;
    std::array<std::unique_ptr<ButtonAttachment>, 5> buttonAttachments;
    std::unique_ptr<ComboAttachment> osAttachment;
    PjesMeter inputMeter { PjesMeter::Kind::Input }, outputMeter { PjesMeter::Kind::Output }, grMeter { PjesMeter::Kind::GainReduction };
    void timerCallback() override;
    void setCategory(int index);
    void chooseSavePreset();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PjesCompAudioProcessorEditor)
};
