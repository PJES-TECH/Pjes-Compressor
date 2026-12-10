#include "PluginEditor.h"
#include "PresetManager.h"

namespace
{
const std::array<const char*, 9> ids { "input", "threshold", "ratio", "attack", "release", "makeup", "output", "mix", "scHp" };
const std::array<const char*, 9> names { "INPUT", "THRESHOLD", "RATIO", "ATTACK", "RELEASE", "MAKEUP", "OUTPUT", "MIX", "SC HP" };
const std::array<const char*, 5> toggleIds { "bypass", "autoGain", "noise", "extSC", "scListen" };
const std::array<const char*, 5> toggleNames { "BYPASS", "AUTO GAIN", "ANALOG NOISE", "EXT SC", "SC LISTEN" };
}

PjesCompAudioProcessorEditor::PjesCompAudioProcessorEditor(PjesCompAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setLookAndFeel(&look); setSize(1120, 710);
    for (int i = 0; i < 9; ++i)
    {
        auto& s = i == 8 ? scSlider : knobs[static_cast<size_t>(i < 7 ? i : i - 1)];
        s.setSliderStyle(i == 8 ? juce::Slider::LinearVertical : juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 82, 20);
        s.setNumDecimalPlacesToDisplay(i == 2 ? 1 : (i == 4 || i == 8 ? 0 : 1));
        addAndMakeVisible(s); sliderAttachments[static_cast<size_t>(i)] = std::make_unique<SliderAttachment>(processor.parameters, ids[static_cast<size_t>(i)], s);
        labels[static_cast<size_t>(i)].setText(names[static_cast<size_t>(i)], juce::dontSendNotification);
        labels[static_cast<size_t>(i)].setJustificationType(juce::Justification::centred);
        labels[static_cast<size_t>(i)].setColour(juce::Label::textColourId, juce::Colour(0xffd9c58f));
        labels[static_cast<size_t>(i)].setFont(juce::Font(11.0f, juce::Font::bold)); addAndMakeVisible(labels[static_cast<size_t>(i)]);
    }
    for (int i = 0; i < 5; ++i)
    {
        toggles[static_cast<size_t>(i)].setButtonText(toggleNames[static_cast<size_t>(i)]);
        toggles[static_cast<size_t>(i)].setColour(juce::ToggleButton::textColourId, juce::Colour(0xffded0aa));
        addAndMakeVisible(toggles[static_cast<size_t>(i)]);
        buttonAttachments[static_cast<size_t>(i)] = std::make_unique<ButtonAttachment>(processor.parameters, toggleIds[static_cast<size_t>(i)], toggles[static_cast<size_t>(i)]);
    }
    presetBox.setTextWhenNothingSelected("Factory presets");
    PresetManager::addPresetsToCombo(presetBox);
    presetBox.onChange = [this] { if (presetBox.getSelectedId() > 0) PresetManager::applyFactory(processor.parameters, presetBox.getSelectedId() - 1); };
    addAndMakeVisible(presetBox);
    for (int i = 0; i < 6; ++i)
    {
        auto& b = categoryButtons[static_cast<size_t>(i)]; b.setButtonText(categories[static_cast<size_t>(i)]);
        b.onClick = [this, i] { setCategory(i); }; addAndMakeVisible(b);
    }
    saveButton.onClick = [this] { chooseSavePreset(); }; addAndMakeVisible(saveButton);
    oversamplingBox.addItemList({ "Off", "2x", "4x" }, 1); addAndMakeVisible(oversamplingBox);
    osAttachment = std::make_unique<ComboAttachment>(processor.parameters, "oversampling", oversamplingBox);
    inputMeter = PjesMeter(PjesMeter::Kind::Input, &processor.inputPeakL, &processor.inputPeakR);
    outputMeter = PjesMeter(PjesMeter::Kind::Output, &processor.outputPeakL, &processor.outputPeakR);
    grMeter.setReduction(&processor.gainReductionDb);
    addAndMakeVisible(inputMeter); addAndMakeVisible(outputMeter); addAndMakeVisible(grMeter);
    startTimerHz(30);
}

PjesCompAudioProcessorEditor::~PjesCompAudioProcessorEditor() { setLookAndFeel(nullptr); }
void PjesCompAudioProcessorEditor::timerCallback() { inputMeter.repaint(); outputMeter.repaint(); grMeter.repaint(); }
void PjesCompAudioProcessorEditor::setCategory(int i)
{
    presetBox.clear(juce::dontSendNotification);
    PresetManager::addPresetsToCombo(presetBox, categories[static_cast<size_t>(i)]);
}
void PjesCompAudioProcessorEditor::chooseSavePreset()
{
    juce::FileChooser chooser("Save PJES COMP 1217 preset", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.xml");
    chooser.launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            if (file != juce::File{}) PresetManager::saveUserPreset(processor.parameters, file);
        });
}
void PjesCompAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0c1523));
    auto bounds = getLocalBounds().toFloat();
    juce::ColourGradient bg(juce::Colour(0xff1a2a3d), 0, 0, juce::Colour(0xff0b121e), 0, bounds.getBottom(), false);
    g.setGradientFill(bg); g.fillRoundedRectangle(bounds.reduced(5), 10);
    g.setColour(juce::Colour(0xffa9894e)); g.drawRoundedRectangle(bounds.reduced(5), 10, 1.4f);
    g.setColour(juce::Colour(0xffe1c77f)); g.setFont(juce::Font(25.0f, juce::Font::bold));
    g.drawText("PJES COMP 1217", 0, 12, getWidth(), 34, juce::Justification::centred);
    g.setColour(juce::Colour(0xff9f8957)); g.drawLine(18, 53, getWidth() - 18, 53, 1.0f);
    g.setColour(juce::Colour(0xffd8c99e)); g.setFont(juce::Font(11.0f, juce::Font::bold));
    g.drawText("INPUT", 30, 190, 110, 20, juce::Justification::centred);
    g.drawText("OUTPUT", getWidth() - 142, 190, 110, 20, juce::Justification::centred);
    g.drawText("GAIN REDUCTION", 390, 350, 340, 20, juce::Justification::centred);
    g.setColour(juce::Colour(0xff937846)); g.drawRoundedRectangle(175, 405, getWidth() - 350, 235, 8, 1.0f);
    g.setColour(juce::Colour(0xffaa9a73)); g.setFont(juce::Font(10.0f));
    g.drawText("RMS / PEAK HYBRID  |  SOFT KNEE  |  CLEAN VCA DYNAMICS  |  VST3  |  AUDIO UNIT  |  macOS & Windows",
        0, getHeight() - 25, getWidth(), 18, juce::Justification::centred);
}
void PjesCompAudioProcessorEditor::resized()
{
    const int w = getWidth();
    presetBox.setBounds(22, 62, 160, 27);
    for (int i = 0; i < 6; ++i) categoryButtons[static_cast<size_t>(i)].setBounds(190 + i * 87, 62, 82, 27);
    saveButton.setBounds(715, 62, 55, 27);
    const int toggleX = 25; for (int i = 0; i < 5; ++i) toggles[static_cast<size_t>(i)].setBounds(toggleX + i * 112, 101, 108, 24);
    oversamplingBox.setBounds(w - 180, 62, 145, 27);
    inputMeter.setBounds(34, 214, 100, 180); outputMeter.setBounds(w - 134, 214, 100, 180);
    grMeter.setBounds((w - 330) / 2, 208, 330, 150);
    // Input/output trims sit immediately under their meter columns.
    knobs[0].setBounds(30, 399, 110, 95); labels[0].setBounds(30, 382, 110, 18);
    scSlider.setBounds(w - 205, 190, 48, 205); labels[8].setBounds(w - 220, 174, 78, 18);
    const int startX = 190, gap = (w - startX - 185) / 6;
    for (int i = 1; i < 8; ++i)
    {
        const int slot = i - 1;
        const int x = startX + slot * gap;
        knobs[static_cast<size_t>(i - 1)].setBounds(x, 444, gap - 4, 105);
        labels[static_cast<size_t>(i)].setBounds(x, 426, gap - 4, 20);
    }
    // Avoid duplicate INPUT control: the bottom row represents the six dynamics controls.
    knobs[0].setBounds(25, 399, 105, 95);
}
