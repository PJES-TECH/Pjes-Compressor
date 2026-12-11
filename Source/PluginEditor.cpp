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
    setSize(1696, 620);
    setResizable(true, true);
    setResizeLimits(848, 310, 1696, 620);

    for (int i = 0; i < static_cast<int>(parameterIds.size()); ++i)
    {
        auto& slider = i == 8 ? scSlider : knobs[static_cast<size_t>(i)];
        slider.setSliderStyle(i == 8 ? juce::Slider::LinearVertical
                                     : juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 82, 20);
        slider.setTextValueSuffix(parameterUnits[static_cast<size_t>(i)]);
        slider.setNumDecimalPlacesToDisplay(i == 2 ? 1 : (i == 4 || i == 8 ? 0 : 1));

        if (i == 0 || i == 2 || i == 5 || i == 6 || i == 7)
            addAndMakeVisible(slider);
        else
            slider.setVisible(false);

        sliderAttachments[static_cast<size_t>(i)] =
            std::make_unique<SliderAttachment>(processor.parameters, parameterIds[static_cast<size_t>(i)], slider);

        auto& label = labels[static_cast<size_t>(i)];
        label.setText(parameterNames[static_cast<size_t>(i)], juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::textColourId, juce::Colours::white);
        label.setFont(juce::Font(24.0f, juce::Font::plain));

        if (i == 0 || i == 2 || i == 5 || i == 6 || i == 7)
            addAndMakeVisible(label);
        else
            label.setVisible(false);
    }

    labels[0].setText("DRIVE", juce::dontSendNotification);
    labels[5].setText("GAIN", juce::dontSendNotification);
    labels[2].setText("", juce::dontSendNotification);
    labels[7].setText("DRY / WET", juce::dontSendNotification);
    labels[6].setText("OUTPUT", juce::dontSendNotification);

    for (int i = 0; i < static_cast<int>(toggleIds.size()); ++i)
    {
        auto& toggle = toggles[static_cast<size_t>(i)];
        toggle.setButtonText(toggleNames[static_cast<size_t>(i)]);
        toggle.setColour(juce::ToggleButton::textColourId, juce::Colour(0xffeef3ef));
        toggle.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xff50dfeb));
        addAndMakeVisible(toggle);
        buttonAttachments[static_cast<size_t>(i)] =
            std::make_unique<ButtonAttachment>(processor.parameters, toggleIds[static_cast<size_t>(i)], toggle);
        toggle.setVisible(true);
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
    presetBox.setVisible(false);

    for (int i = 0; i < static_cast<int>(categories.size()); ++i)
    {
        auto& button = categoryButtons[static_cast<size_t>(i)];
        button.setButtonText(categories[static_cast<size_t>(i)]);
        button.setClickingTogglesState(true);
        button.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff111c2c));
        button.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff88703f));
        button.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffedf2ef));
        button.setColour(juce::TextButton::textColourOnId, juce::Colour(0xffffe8ae));
        button.onClick = [this, i] { setCategory(i); };
        button.setVisible(false);
    }

    saveButton.onClick = [this] { chooseSavePreset(); };
    saveButton.setVisible(false);
    oversamplingBox.addItemList({ "Off", "2x", "4x" }, 1);
    oversamplingBox.setVisible(true);
    osAttachment = std::make_unique<ComboAttachment>(processor.parameters, "oversampling", oversamplingBox);

    inputMeter.setMeters(&processor.inputPeakL, &processor.inputPeakR);
    outputMeter.setMeters(&processor.outputPeakL, &processor.outputPeakR);
    grMeter.setReduction(&processor.gainReductionDb);
    addAndMakeVisible(inputMeter);
    addAndMakeVisible(outputMeter);
    grMeter.setVisible(false);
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
    repaint();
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
    const float sx = getWidth() / 1696.0f;
    const float sy = getHeight() / 620.0f;
    const auto bounds = getLocalBounds().toFloat();

    g.fillAll(juce::Colour(0xff16191d));

    juce::ColourGradient metal(
        juce::Colour(0xffaeb3b5), 0.0f, 0.0f,
        juce::Colour(0xff565c60), 0.0f, bounds.getHeight(), false);
    g.setGradientFill(metal);
    g.fillRoundedRectangle(bounds.reduced(10.0f * sx, 8.0f * sy), 9.0f * sx);

    juce::ColourGradient bevel(
        juce::Colour(0xffeef0ed), bounds.getX(), bounds.getY(),
        juce::Colour(0xff6f7578), bounds.getRight(), bounds.getBottom(), false);
    g.setGradientFill(bevel);
    g.drawRoundedRectangle(bounds.reduced(10.0f * sx, 8.0f * sy),
                           9.0f * sx, 3.0f * sx);

    g.setColour(juce::Colour(0xff3f4447).withAlpha(0.45f));
    for (int y = 18; y < 620; y += 7)
    {
        const int horizontalY = juce::roundToInt(static_cast<float>(y) * sy);
        g.drawHorizontalLine(horizontalY,
                             juce::roundToInt(18.0f * sx),
                             bounds.getRight() - juce::roundToInt(18.0f * sx),
                             0.25f);
    }

    const float outerInset = 42.0f * sx;
    const float panelTop = 84.0f * sy;
    const float panelBottom = 468.0f * sy;

    g.setColour(juce::Colour(0xff17191b).withAlpha(0.96f));
    g.fillRoundedRectangle(outerInset, panelTop,
                           bounds.getWidth() - outerInset * 2.0f,
                           panelBottom - panelTop, 12.0f * sx);

    g.setColour(juce::Colour(0xff6d7477).withAlpha(0.95f));
    g.drawRoundedRectangle(outerInset, panelTop,
                           bounds.getWidth() - outerInset * 2.0f,
                           panelBottom - panelTop,
                           12.0f * sx, 2.0f * sx);

    g.setColour(juce::Colour(0xffdfe4df));
    g.setFont(juce::Font(29.0f * sy, juce::Font::bold));
    const float reductionDb = juce::jlimit(0.0f, 24.0f,
        processor.gainReductionDb.load(std::memory_order_relaxed));
    g.drawText("REDUCTION   " + juce::String(reductionDb, 2) + " dB",
               juce::Rectangle<float>(0.0f, 118.0f * sy,
                                      bounds.getWidth(), 38.0f * sy).toNearestInt(),
               juce::Justification::centred);

    g.setFont(juce::Font(16.0f * sy, juce::Font::plain));
    const char* dots[] = { "-40", "-30", "-24", "-20", "-15", "-10", "-6", "-3", "0" };
    const float dotStart = 710.0f * sx;
    const float dotGap = 46.0f * sx;
    for (int i = 0; i < 9; ++i)
    {
        g.setColour(juce::Colour(0xffdfe4df));
        g.drawText(dots[i], juce::roundToInt(dotStart + i * dotGap - 20.0f * sx),
                   juce::roundToInt(154.0f * sy), juce::roundToInt(40.0f * sx),
                   juce::roundToInt(20.0f * sy), juce::Justification::centred);
        g.setColour(i >= 7 ? juce::Colour(0xff50dfeb) : juce::Colour(0xff30383a));
        g.fillEllipse(dotStart + i * dotGap - 7.0f * sx, 176.0f * sy,
                      14.0f * sx, 14.0f * sx);
    }

    g.setColour(juce::Colour(0xffdfe4df));
    g.setFont(juce::Font(28.0f * sy, juce::Font::plain));
    g.drawText("PEAK REDUCTION",
               juce::Rectangle<float>(0.0f, 530.0f * sy,
                                      bounds.getWidth(), 36.0f * sy).toNearestInt(),
               juce::Justification::centred);

    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(34.0f * sy, juce::Font::bold));
    g.drawText("IN", 116.0f * sx, 586.0f * sy,
               80.0f * sx, 28.0f * sy, juce::Justification::centred);
    g.drawText("OUT", 1496.0f * sx, 586.0f * sy,
               80.0f * sx, 28.0f * sy, juce::Justification::centred);

    g.setFont(juce::Font(34.0f * sy, juce::Font::bold));
    g.drawText("steinberg", 84.0f * sx, 582.0f * sy,
               260.0f * sx, 38.0f * sy, juce::Justification::left);
    g.drawText("blackvalve", 1450.0f * sx, 582.0f * sy,
               210.0f * sx, 38.0f * sy, juce::Justification::right);

    g.setColour(juce::Colour(0xfff5f7f4));
    g.fillEllipse(juce::Rectangle<float>(58.0f * sx, 552.0f * sy,
                                       10.0f * sx, 10.0f * sy));
    g.setColour(juce::Colour(0xff777e7d));
    g.drawEllipse(juce::Rectangle<float>(58.0f * sx, 552.0f * sy,
                                         10.0f * sx, 10.0f * sy),
                  1.0f * sx);
}

void PjesCompAudioProcessorEditor::resized()
{
    const float sx = getWidth() / 1696.0f;
    const float sy = getHeight() / 620.0f;
    auto X = [sx](float value) { return juce::roundToInt(value * sx); };
    auto Y = [sy](float value) { return juce::roundToInt(value * sy); };

    inputMeter.setBounds(X(128), Y(215), X(92), Y(260));
    outputMeter.setBounds(getWidth() - X(220), Y(215), X(92), Y(260));

    const auto placeKnob = [this, X, Y](int parameterIndex, float cx, float cy, float size)
    {
        auto& knob = knobs[static_cast<size_t>(parameterIndex)];
        const int w = X(size);
        const int h = Y(size);
        knob.setBounds(X(cx) - w / 2, Y(cy) - h / 2, w, h);
        knob.setTextBoxStyle(juce::Slider::TextBoxAbove, false,
                             juce::jmin(X(150), w), Y(34));
    };

    placeKnob(0, 320.0f, 390.0f, 170.0f);
    placeKnob(5, 580.0f, 390.0f, 170.0f);
    placeKnob(2, 848.0f, 390.0f, 310.0f);
    placeKnob(7, 1110.0f, 390.0f, 170.0f);
    placeKnob(6, 1370.0f, 390.0f, 170.0f);

    labels[0].setBounds(X(220), Y(462), X(200), Y(38));
    labels[5].setBounds(X(480), Y(462), X(200), Y(38));
    labels[7].setBounds(X(1010), Y(462), X(200), Y(38));
    labels[6].setBounds(X(1270), Y(462), X(200), Y(38));

    for (int i = 0; i < static_cast<int>(toggles.size()); ++i)
    {
        toggles[static_cast<size_t>(i)].setBounds(
            X(520 + i * 122), Y(205), X(112), Y(38));
        toggles[static_cast<size_t>(i)].setFont(juce::Font(13.0f * sy, juce::Font::bold));
    }

    oversamplingBox.setBounds(X(1380), Y(205), X(118), Y(38));

    labels[0].setFont(juce::Font(26.0f * sy, juce::Font::plain));
    labels[5].setFont(juce::Font(26.0f * sy, juce::Font::plain));
    labels[7].setFont(juce::Font(26.0f * sy, juce::Font::plain));
    labels[6].setFont(juce::Font(26.0f * sy, juce::Font::plain));
}
