#include "PresetManager.h"

const std::array<PresetManager::Preset, 18>& PresetManager::factoryPresets()
{
    static const std::array<Preset, 18> presets {{
        { "VOCAL", "Smooth Leveler", -22, 2.2f, 18, 260, 2, 100 }, { "VOCAL", "Presence Control", -20, 3.5f, 5, 180, 1, 100 }, { "VOCAL", "Warm Lead Glue", -18, 2.8f, 12, 340, 2.5f, 100 },
        { "DRUMS", "Punch & Snap", -14, 4.5f, 8, 120, 1, 100 }, { "DRUMS", "Snare / Kick", -16, 5, 2, 95, 1.5f, 100 }, { "DRUMS", "Drum Bus Glue", -20, 2, 25, 220, 1.5f, 85 },
        { "GUITAR", "Acoustic Strum", -20, 2.5f, 15, 250, 1.5f, 100 }, { "GUITAR", "Clean Funk", -16, 3.5f, 4, 130, 1, 100 }, { "GUITAR", "Sustained Lead", -24, 4, 20, 420, 3, 100 },
        { "AFROBEAT", "Percussive Groove", -18, 3, 10, 180, 1.5f, 90 }, { "AFROBEAT", "Log Drum Pocket", -20, 3.5f, 22, 300, 2, 100 }, { "AFROBEAT", "Shaker / Rim Bus", -15, 2.3f, 3, 110, 1, 85 },
        { "PIANO", "Expressive Keys", -16, 2.2f, 25, 380, 1, 100 }, { "PIANO", "Warm Chord Bed", -22, 2.5f, 35, 500, 2, 90 }, { "PIANO", "Piano Control", -18, 3, 12, 260, 1, 100 },
        { "SYNTH", "Pad Leveler", -24, 2.2f, 35, 600, 2, 100 }, { "SYNTH", "Bass / Arp Snap", -16, 4, 3, 150, 1.5f, 100 }, { "SYNTH", "Wide Synth Glue", -20, 2, 18, 320, 1.5f, 80 }
    }};
    return presets;
}
void PresetManager::addPresetsToCombo(juce::ComboBox& combo, const juce::String& category)
{
    combo.clear(juce::dontSendNotification);
    const auto& presets = factoryPresets();
    for (int i = 0; i < static_cast<int>(presets.size()); ++i)
    {
        const auto& preset = presets[static_cast<size_t>(i)];
        if (category.isEmpty() || category == preset.category)
            combo.addItem(juce::String(preset.category) + " / " + preset.name, i + 1);
    }

    if (category.isEmpty())
    {
        const auto files = userPresetFiles();
        for (int i = 0; i < files.size(); ++i)
            combo.addItem("USER / " + files.getReference(i).getFileNameWithoutExtension(), 1001 + i);
    }
}
void PresetManager::applyFactory(juce::AudioProcessorValueTreeState& state, int index)
{
    if (!juce::isPositiveAndBelow(index, (int)factoryPresets().size())) return;
    const auto& p = factoryPresets()[static_cast<size_t>(index)];
    const std::array<std::pair<const char*, float>, 6> values {{
        { "threshold", p.threshold }, { "ratio", p.ratio }, { "attack", p.attack },
        { "release", p.release }, { "makeup", p.makeup }, { "mix", p.mix }
    }};
    for (const auto& item : values)
        if (auto* parameter = state.getParameter(item.first)) parameter->setValueNotifyingHost(parameter->getNormalisableRange().convertTo0to1(item.second));
}
bool PresetManager::applyUserPreset(juce::AudioProcessorValueTreeState& state, int index)
{
    const auto files = userPresetFiles();
    if (!juce::isPositiveAndBelow(index, files.size()))
        return false;

    juce::XmlDocument document(files.getReference(index));
    auto xml = document.getDocumentElement();
    if (xml == nullptr || !xml->hasTagName(state.state.getType()))
        return false;

    state.replaceState(juce::ValueTree::fromXml(*xml));
    return true;
}

bool PresetManager::saveUserPreset(juce::AudioProcessorValueTreeState& state, const juce::File& file)
{
    if (file.getFileName().isEmpty() || !file.getParentDirectory().createDirectory().wasOk())
        return false;
    if (auto xml = state.copyState().createXml())
    {
        xml->setAttribute("presetName", file.getFileNameWithoutExtension());
        return xml->writeTo(file);
    }
    return false;
}

juce::File PresetManager::userPresetDirectory()
{
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
        .getChildFile("PJES COMP 1217 Presets");
}

juce::Array<juce::File> PresetManager::userPresetFiles()
{
    juce::Array<juce::File> files;
    userPresetDirectory().findChildFiles(files, juce::File::findFiles, false, "*.xml");
    files.sort();
    return files;
}
