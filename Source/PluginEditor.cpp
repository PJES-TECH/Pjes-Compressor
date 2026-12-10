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
    setSize(400, 250);
    setResizable(true, true);
    setResizeLimits(400, 250, 1600, 1000);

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
    const float sx = getWidth() / 400.0f;
    const float sy = getHeight() / 250.0f;
    const auto bounds = getLocalBounds().toFloat();

    g.fillAll(juce::Colour(0xff080e18));

    juce::ColourGradient background(
        juce::Colour(0xff1a2a3d), 0.0f, 0.0f,
        juce::Colour(0xff090f19), 0.0f, bounds.getBottom(), false);

    g.setGradientFill(background);
    g.fillRoundedRectangle(bounds.reduced(4.0f * sx, 4.0f * sy), 8.0f * sx);

    g.setColour(juce::Colour(0xffa9894e));
    g.drawRoundedRectangle(bounds.reduced(4.0f * sx, 4.0f * sy),
                           8.0f * sx, 1.2f * sx);

    g.setColour(juce::Colour(0xffe1c77f));
    g.setFont(juce::Font(15.0f * sy, juce::Font::bold));
    g.drawText("PJES COMP 1217",
               juce::Rectangle<int>(0, 4 * static_cast<int>(sy),
                                    getWidth(), 19 * static_cast<int>(sy)),
               juce::Justification::centred);

    g.setColour(juce::Colour(0xff9f8957));
    g.drawLine(8.0f * sx, 24.0f * sy,
               bounds.getRight() - 8.0f * sx, 24.0f * sy, 1.0f * sy);

    g.setColour(juce::Colour(0xffd8c99e));
    g.setFont(juce::Font(8.0f * sy, juce::Font::bold));

    g.drawText("INPUT", 5, static_cast<int>(72 * sy),
               static_cast<int>(36 * sx), static_cast<int>(12 * sy),
               juce::Justification::centred);

    g.drawText("OUTPUT",
               getWidth() - static_cast<int>(41 * sx),
               static_cast<int>(72 * sy),
               static_cast<int>(36 * sx), static_cast<int>(12 * sy),
               juce::Justification::centred);

    g.drawText("GAIN REDUCTION",
               static_cast<int>(95 * sx), static_cast<int>(69 * sy),
               static_cast<int>(210 * sx), static_cast<int>(12 * sy),
               juce::Justification::centred);

    g.setColour(juce::Colour(0xff937846));
    g.drawRoundedRectangle(5.0f * sx, 141.0f * sy,
                           bounds.getWidth() - 10.0f * sx,
                           92.0f * sy, 5.0f * sx, 0.8f * sx);

    g.setColour(juce::Colour(0xffaa9a73));
    g.setFont(juce::Font(7.0f * sy));
    g.drawText("PJES TECHNOLOGIES  |  RMS / PEAK HYBRID  |  SOFT KNEE",
               0, getHeight() - static_cast<int>(12 * sy),
               getWidth(), static_cast<int>(9 * sy),
               juce::Justification::centred);
}

void PjesCompAudioProcessorEditor::resized()
{
    const float sx = getWidth() / 400.0f;
    const float sy = getHeight() / 250.0f;

    auto X = [sx](float value) { return juce::roundToInt(value * sx); };
    auto Y = [sy](float value) { return juce::roundToInt(value * sy); };

    // Compact preset toolbar.
    presetBox.setBounds(X(7), Y(28), X(88), Y(18));

    for (int i = 0; i < static_cast<int>(categoryButtons.size()); ++i)
    {
        auto& button = categoryButtons[static_cast<size_t>(i)];
        button.setBounds(X(99 + i * 36), Y(28), X(34), Y(18));
        button.setFont(juce::Font(6.0f * sy, juce::Font::bold));
    }

    saveButton.setBounds(X(317), Y(28), X(34), Y(18));
    saveButton.setFont(juce::Font(7.0f * sy, juce::Font::bold));

    oversamplingBox.setBounds(X(354), Y(28), X(39), Y(18));

    // Compressor switches.
    const int toggleWidth = (getWidth() - X(12)) / 5;

    for (int i = 0; i < static_cast<int>(toggles.size()); ++i)
    {
        auto& toggle = toggles[static_cast<size_t>(i)];
        toggle.setBounds(X(6) + i * toggleWidth, Y(49),
                         toggleWidth, Y(18));
        toggle.setFont(juce::Font(7.0f * sy, juce::Font::bold));
    }

    // Stereo level meters and central analogue gain-reduction meter.
    inputMeter.setBounds(X(6), Y(84), X(34), Y(55));
    outputMeter.setBounds(getWidth() - X(40), Y(84), X(34), Y(55));
    grMeter.setBounds(X(105), Y(83), X(190), Y(56));

    // Sidechain high-pass control.
    labels[8].setBounds(X(310), Y(72), X(48), Y(12));
    labels[8].setFont(juce::Font(7.0f * sy, juce::Font::bold));
    scSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false,
                             X(46), Y(13));
    scSlider.setBounds(X(310), Y(85), X(48), Y(55));

    // Eight rotary controls, evenly distributed along the bottom panel.
    const float slotWidth = (getWidth() - X(12)) / 8.0f;

    for (int i = 0; i < 8; ++i)
    {
        const int x = X(6) + juce::roundToInt(i * slotWidth);
        const int w = juce::jmax(1, juce::roundToInt(slotWidth) - X(2));

        labels[static_cast<size_t>(i)].setBounds(
            x, Y(143), w, Y(12));
        labels[static_cast<size_t>(i)].setFont(
            juce::Font(7.0f * sy, juce::Font::bold));

        knobs[static_cast<size_t>(i)].setTextBoxStyle(
            juce::Slider::TextBoxBelow, false, juce::jmax(30, w - X(2)), Y(13));

        knobs[static_cast<size_t>(i)].setBounds(
            x + X(1), Y(155), w, Y(76));
    }
}
