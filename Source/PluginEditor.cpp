#include "PluginEditor.h"
#include "PresetManager.h"
#include <memory>

namespace
{
const std::array<const char*, 9> parameterIds {
    "input", "threshold", "ratio", "attack", "release", "makeup", "output", "mix", "scHp"
};
const std::array<const char*, 9> parameterNames {
    "INPUT TRIM", "THRESHOLD", "RATIO", "ATTACK", "RELEASE", "OUTPUT", "OUTPUT TRIM", "MIX", "SC HP"
};
const std::array<const char*, 9> parameterUnits {
    " dB", " dB", ":1", " ms", " ms", " dB", " dB", " %", " Hz"
};
const std::array<const char*, 5> toggleIds { "bypass", "autoGain", "noise", "extSC", "scListen" };
const std::array<const char*, 5> toggleNames { "BYPASS", "AUTO GAIN", "ANALOG NOISE", "EXT SC", "SC LISTEN" };
}

PjesCompAudioProcessorEditor::PjesCompAudioProcessorEditor(PjesCompAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setLookAndFeel(&look);
    setSize(1120, 710);

    for (int i = 0; i < static_cast<int>(parameterIds.size()); ++i)
    {
        auto& slider = i == 8 ? scSlider : knobs[static_cast<size_t>(i)];
        slider.setSliderStyle(i == 8 ? juce::Slider::LinearVertical
                                     : juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 82, 20);
        slider.setTextValueSuffix(parameterUnits[static_cast<size_t>(i)]);
        slider.setNumDecimalPlacesToDisplay(i == 2 ? 1 : (i == 4 || i == 8 ? 0 : 1));
        addAndMakeVisible(slider);
        sliderAttachments[static_cast<size_t>(i)] =
            std::make_unique<SliderAttachment>(processor.parameters, parameterIds[static_cast<size_t>(i)], slider);

        auto& label = labels[static_cast<size_t>(i)];
        label.setText(parameterNames[static_cast<size_t>(i)], juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::textColourId, juce::Colour(0xffd9c58f));
        label.setFont(juce::Font(10.0f, juce::Font::bold));
        addAndMakeVisible(label);
    }

    for (int i = 0; i < static_cast<int>(toggleIds.size()); ++i)
    {
        auto& toggle = toggles[static_cast<size_t>(i)];
        toggle.setButtonText(toggleNames[static_cast<size_t>(i)]);
        toggle.setColour(juce::ToggleButton::textColourId, juce::Colour(0xffded0aa));
        toggle.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xffd8b86e));
        addAndMakeVisible(toggle);
        buttonAttachments[static_cast<size_t>(i)] =
            std::make_unique<ButtonAttachment>(processor.parameters, toggleIds[static_cast<size_t>(i)], toggle);
    }

    presetBox.setTextWhenNothingSelected("Factory presets");
    PresetManager::addPresetsToCombo(presetBox);
    presetBox.onChange = [this]
    {
        const int selectedId = presetBox.getSelectedId();
        if (selectedId >= 1001)
        {
            if (!PresetManager::applyUserPreset(processor.parameters, selectedId - 1001))
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                    "Preset could not be loaded", "The selected user preset could not be read.");
        }
        else if (selectedId > 0)
        {
            PresetManager::applyFactory(processor.parameters, selectedId - 1);
        }
    };
    addAndMakeVisible(presetBox);

    for (int i = 0; i < static_cast<int>(categories.size()); ++i)
    {
        auto& button = categoryButtons[static_cast<size_t>(i)];
        button.setButtonText(categories[static_cast<size_t>(i)]);
        button.setClickingTogglesState(true);
        button.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff111c2c));
        button.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff88703f));
        button.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffd9c58f));
        button.setColour(juce::TextButton::textColourOnId, juce::Colour(0xffffe8ae));
        button.onClick = [this, i] { setCategory(i); };
        addAndMakeVisible(button);
    }

    saveButton.onClick = [this] { chooseSavePreset(); };
    addAndMakeVisible(saveButton);
    oversamplingBox.addItemList({ "Off", "2x", "4x" }, 1);
    addAndMakeVisible(oversamplingBox);
    osAttachment = std::make_unique<ComboAttachment>(processor.parameters, "oversampling", oversamplingBox);

    inputMeter.setMeters(&processor.inputPeakL, &processor.inputPeakR);
    outputMeter.setMeters(&processor.outputPeakL, &processor.outputPeakR);
    grMeter.setReduction(&processor.gainReductionDb);
    addAndMakeVisible(inputMeter);
    addAndMakeVisible(outputMeter);
    addAndMakeVisible(grMeter);
    startTimerHz(30);
}

PjesCompAudioProcessorEditor::~PjesCompAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
}

void PjesCompAudioProcessorEditor::timerCallback()
{
    inputMeter.advanceBallistics(1.0f / 30.0f);
    outputMeter.advanceBallistics(1.0f / 30.0f);
    inputMeter.repaint();
    outputMeter.repaint();
    grMeter.advanceBallistics(1.0f / 30.0f);
    grMeter.repaint();
}

void PjesCompAudioProcessorEditor::setCategory(int index)
{
    const bool showAll = !categoryButtons[static_cast<size_t>(index)].getToggleState();
    for (int i = 0; i < static_cast<int>(categoryButtons.size()); ++i)
        categoryButtons[static_cast<size_t>(i)].setToggleState(!showAll && i == index, juce::dontSendNotification);
    PresetManager::addPresetsToCombo(presetBox,
        showAll ? juce::String{} : categories[static_cast<size_t>(index)]);
}

void PjesCompAudioProcessorEditor::chooseSavePreset()
{
    const auto directory = PresetManager::userPresetDirectory();
    auto chooser = std::make_shared<juce::FileChooser>("Save PJES COMP 1217 preset",
        directory.getChildFile("New Preset.xml"), "*.xml");
    juce::Component::SafePointer<PjesCompAudioProcessorEditor> safeThis(this);
    chooser->launchAsync(juce::FileBrowserComponent::saveMode
            | juce::FileBrowserComponent::canSelectFiles
            | juce::FileBrowserComponent::warnAboutOverwriting,
        [safeThis, chooser, directory](const juce::FileChooser& fileChooser)
        {
            if (safeThis == nullptr)
                return;
            const auto file = fileChooser.getResult();
            if (file == juce::File{})
                return;
            if (file.getParentDirectory() != directory)
            {
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                    "Choose the preset folder",
                    "User presets must be saved in Documents/PJES COMP 1217 Presets to appear in the preset menu.");
                return;
            }

            if (!PresetManager::saveUserPreset(safeThis->processor.parameters, file))
            {
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                    "Preset could not be saved", "Check that the preset folder is writable and try again.");
                return;
            }

            for (auto& button : safeThis->categoryButtons)
                button.setToggleState(false, juce::dontSendNotification);
            PresetManager::addPresetsToCombo(safeThis->presetBox);
            const auto files = PresetManager::userPresetFiles();
            for (int i = 0; i < files.size(); ++i)
                if (files.getReference(i) == file)
                {
                    safeThis->presetBox.setSelectedId(1001 + i, juce::sendNotification);
                    break;
                }
        });
}

void PjesCompAudioProcessorEditor::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.fillAll(juce::Colour(0xff0a121f));
    juce::ColourGradient background(juce::Colour(0xff1a2a3d), 0.0f, 0.0f,
                                    juce::Colour(0xff0b121e), 0.0f, bounds.getBottom(), false);
    g.setGradientFill(background);
    g.fillRoundedRectangle(bounds.reduced(5.0f), 10.0f);
    g.setColour(juce::Colour(0xffa9894e));
    g.drawRoundedRectangle(bounds.reduced(5.0f), 10.0f, 1.4f);

    g.setColour(juce::Colour(0xffe1c77f));
    g.setFont(juce::Font(25.0f, juce::Font::bold));
    g.drawText("PJES COMP 1217", 0, 9, getWidth(), 34, juce::Justification::centred);
    g.setColour(juce::Colour(0xff9f8957));
    g.drawLine(18.0f, 51.0f, static_cast<float>(getWidth() - 18), 51.0f, 1.0f);

    g.setColour(juce::Colour(0xffd8c99e));
    g.setFont(juce::Font(10.0f, juce::Font::bold));
    g.drawText("VST3  |  AU", 936, 61, 160, 16, juce::Justification::centredRight);
    g.drawText("macOS  /  Windows", 936, 78, 160, 16, juce::Justification::centredRight);
    g.drawText("INPUT", 20, 153, 120, 18, juce::Justification::centred);
    g.drawText("OUTPUT", getWidth() - 140, 153, 120, 18, juce::Justification::centred);
    g.drawText("GAIN REDUCTION", 350, 352, 420, 20, juce::Justification::centred);

    g.setColour(juce::Colour(0xff937846));
    g.drawRoundedRectangle(156.0f, 426.0f, static_cast<float>(getWidth() - 312), 239.0f, 8.0f, 1.0f);
    g.setColour(juce::Colour(0xffd8c99e));
    g.setFont(juce::Font(10.0f, juce::Font::bold));
    g.drawText("DYNAMICS", 170, 429, 90, 18, juce::Justification::left);

    g.setColour(juce::Colour(0xffaa9a73));
    g.setFont(juce::Font(9.0f));
    g.drawText("RMS / PEAK HYBRID  |  SOFT KNEE  |  CLEAN VCA DYNAMICS  |  VST3  |  AUDIO UNIT  |  macOS & Windows",
        0, getHeight() - 24, getWidth(), 16, juce::Justification::centred);
}

void PjesCompAudioProcessorEditor::resized()
{
    const int width = getWidth();
    presetBox.setBounds(20, 60, 160, 28);
    for (int i = 0; i < static_cast<int>(categoryButtons.size()); ++i)
        categoryButtons[static_cast<size_t>(i)].setBounds(188 + i * 75, 60, 70, 28);
    saveButton.setBounds(647, 60, 56, 28);
    oversamplingBox.setBounds(775, 60, 130, 28);

    for (int i = 0; i < static_cast<int>(toggles.size()); ++i)
        toggles[static_cast<size_t>(i)].setBounds((width - 565) / 2 + i * 113, 99, 110, 24);

    inputMeter.setBounds(25, 176, 108, 174);
    outputMeter.setBounds(width - 133, 176, 108, 174);
    grMeter.setBounds((width - 420) / 2, 170, 420, 175);

    labels[0].setBounds(19, 354, 120, 18);
    knobs[0].setBounds(20, 369, 118, 104);
    labels[6].setBounds(width - 139, 354, 120, 18);
    knobs[6].setBounds(width - 138, 369, 118, 104);

    labels[8].setBounds(width - 220, 157, 80, 18);
    scSlider.setBounds(width - 218, 180, 62, 211);

    const std::array<int, 6> dynamics { 1, 2, 3, 4, 5, 7 };
    const int slotWidth = (width - 344) / 6;
    for (int i = 0; i < static_cast<int>(dynamics.size()); ++i)
    {
        const int parameter = dynamics[static_cast<size_t>(i)];
        const int x = 172 + i * slotWidth;
        labels[static_cast<size_t>(parameter)].setBounds(x, 444, slotWidth, 18);
        knobs[static_cast<size_t>(parameter)].setBounds(x + 2, 458, slotWidth - 4, 182);
    }
}
