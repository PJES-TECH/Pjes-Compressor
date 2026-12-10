#pragma once
#include <JuceHeader.h>

class PjesLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    PjesLookAndFeel();
    juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&,
                          bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override;
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawLinearSlider(juce::Graphics&, int, int, int, int, float, float, float,
                          juce::Slider::SliderStyle, juce::Slider&) override;
    void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
};

class PjesMeter final : public juce::Component
{
public:
    enum class Kind { Input, Output, GainReduction };
    PjesMeter(Kind k, std::atomic<float>* a = nullptr, std::atomic<float>* b = nullptr);
    void paint(juce::Graphics&) override;
    void setMeters(std::atomic<float>* a, std::atomic<float>* b) { left = a; right = b; }
    void setReduction(std::atomic<float>* value) { reduction = value; }
    void advanceBallistics(float deltaSeconds);
private:
    Kind kind;
    std::atomic<float>* left = nullptr;
    std::atomic<float>* right = nullptr;
    std::atomic<float>* reduction = nullptr;
    float displayedLeft = 0.0f;
    float displayedRight = 0.0f;
    float displayedReduction = 0.0f;
    float needleVelocity = 0.0f;
};
