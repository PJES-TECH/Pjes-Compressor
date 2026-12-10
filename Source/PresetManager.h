#pragma once
#include <JuceHeader.h>
#include <array>

class PresetManager
{
public:
    struct Preset { const char* category; const char* name; float threshold, ratio, attack, release, makeup, mix; };
    static const std::array<Preset, 18>& factoryPresets();
    static void addPresetsToCombo(juce::ComboBox&, const juce::String& category = {});
    static void applyFactory(juce::AudioProcessorValueTreeState&, int index);
    static bool applyUserPreset(juce::AudioProcessorValueTreeState&, int index);
    static bool saveUserPreset(juce::AudioProcessorValueTreeState&, const juce::File&);
    static juce::File userPresetDirectory();
    static juce::Array<juce::File> userPresetFiles();
};
