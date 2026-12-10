#pragma once
#include <JuceHeader.h>

class PjesLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    PjesLookAndFeel();
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawLinearSlider(juce::Graphics&, int, int, int, int, float, float, float,
                          juce::Slider::SliderStyle, juce::Slider&) override;
    void drawComboBox(juce::Graphics&, int, int, int, int, bool, int, int, int, int, juce::ComboBox&) override;
};

class PjesMeter final : public juce::Component
{
public:
    enum class Kind { Input, Output, GainReduction };
    PjesMeter(Kind k, std::atomic<float>* a = nullptr, std::atomic<float>* b = nullptr);
    void paint(juce::Graphics&) override;
    void setReduction(std::atomic<float>* value) { reduction = value; }
private:
    Kind kind;
    std::atomic<float>* left = nullptr;
    std::atomic<float>* right = nullptr;
    std::atomic<float>* reduction = nullptr;
};
