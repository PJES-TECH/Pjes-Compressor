#include "LookAndFeel.h"

PjesLookAndFeel::PjesLookAndFeel()
{
    setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffe6d5aa));
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::ComboBox::textColourId, juce::Colour(0xffead8ad));
    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff101b2c));
}

void PjesLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos,
                                       float start, float end, juce::Slider&)
{
    auto bounds = juce::Rectangle<float>((float)x, (float)y, (float)w, (float)h).reduced(7.0f);
    const float d = juce::jmin(bounds.getWidth(), bounds.getHeight());
    bounds = bounds.withSizeKeepingCentre(d, d);
    const auto centre = bounds.getCentre();
    g.setColour(juce::Colour(0xff070d17)); g.fillEllipse(bounds.translated(2.0f, 3.0f));
    juce::ColourGradient cap(juce::Colour(0xffb89959), bounds.getX(), bounds.getY(),
                             juce::Colour(0xff182b41), bounds.getRight(), bounds.getBottom(), false);
    g.setGradientFill(cap); g.fillEllipse(bounds);
    g.setColour(juce::Colour(0xffe2c47c)); g.drawEllipse(bounds, 1.2f);
    const float angle = start + pos * (end - start);
    juce::Path pointer; pointer.addRoundedRectangle(-1.5f, -d * 0.39f, 3.0f, d * 0.22f, 1.0f);
    g.setColour(juce::Colour(0xffffe8a4)); g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
    for (int i = 0; i <= 10; ++i)
    {
        const float a = start + (end - start) * (float)i / 10.0f;
        const auto p1 = centre.getPointOnCircumference(d * 0.53f, a);
        const auto p2 = centre.getPointOnCircumference(d * 0.62f, a);
        g.setColour(i > 7 ? juce::Colour(0xffbf674a) : juce::Colour(0xffd5bd85));
        g.drawLine(p1.x, p1.y, p2.x, p2.y, 1.2f);
    }
}

void PjesLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float, float, float pos,
                                       juce::Slider::SliderStyle, juce::Slider&)
{
    auto r = juce::Rectangle<float>((float)x, (float)y, (float)w, (float)h).reduced(12.0f, 4.0f);
    const float cx = r.getCentreX();
    g.setColour(juce::Colour(0xff050b13)); g.fillRoundedRectangle(cx - 3.0f, r.getY(), 6.0f, r.getHeight(), 3.0f);
    g.setColour(juce::Colour(0xffd2b56c)); g.fillRoundedRectangle(cx - 1.0f, pos, 2.0f, r.getBottom() - pos, 1.0f);
    g.setColour(juce::Colour(0xffdfc783)); g.fillRoundedRectangle(cx - 8.0f, pos - 5.0f, 16.0f, 10.0f, 3.0f);
}

void PjesLookAndFeel::drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    auto r = juce::Rectangle<float>(0, 0, (float)w, (float)h);
    g.setColour(juce::Colour(0xff101a29)); g.fillRoundedRectangle(r, 4.0f);
    g.setColour(juce::Colour(0xff997c45)); g.drawRoundedRectangle(r.reduced(0.5f), 4.0f, 1.0f);
    juce::Path arrow; arrow.addTriangle((float)w - 17, (float)h * 0.43f, (float)w - 9, (float)h * 0.43f, (float)w - 13, (float)h * 0.58f);
    g.setColour(juce::Colour(0xffe0c47e)); g.fillPath(arrow);
}

PjesMeter::PjesMeter(Kind k, std::atomic<float>* a, std::atomic<float>* b) : kind(k), left(a), right(b) {}
void PjesMeter::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    if (kind == Kind::GainReduction)
    {
        auto face = area.reduced(4.0f, 7.0f);
        g.setColour(juce::Colour(0xffb08e4f)); g.fillRoundedRectangle(face.expanded(4.0f), 9.0f);
        g.setColour(juce::Colour(0xfff1e7c7)); g.fillRoundedRectangle(face, 7.0f);
        g.setColour(juce::Colour(0xff67583d)); g.setFont(juce::Font(12.0f, juce::Font::bold));
        g.drawText("0   1   3   5   7   10   15   20", face.reduced(8).removeFromTop(20).toNearestInt(), juce::Justification::centred);
        const float gr = reduction != nullptr ? juce::jlimit(0.0f, 20.0f, reduction->load(std::memory_order_relaxed)) : 0.0f;
        const float angle = juce::jmap(gr, 0.0f, 20.0f, -0.75f, -2.35f);
        const auto pivot = juce::Point<float>(face.getCentreX(), face.getBottom() - 12.0f);
        juce::Path needle; needle.startNewSubPath(pivot); needle.lineTo(pivot.getPointOnCircumference(face.getWidth() * 0.40f, angle));
        g.setColour(juce::Colour(0xffa43e2d)); g.strokePath(needle, juce::PathStrokeType(2.0f));
        g.setColour(juce::Colour(0xff5e513a)); g.fillEllipse(pivot.x - 4, pivot.y - 4, 8, 8);
        return;
    }
    const float vals[2] = { left ? left->load(std::memory_order_relaxed) : 0.0f,
                            right ? right->load(std::memory_order_relaxed) : 0.0f };
    const float colW = area.getWidth() * 0.34f;
    for (int c = 0; c < 2; ++c)
    {
        auto col = juce::Rectangle<float>(area.getX() + area.getWidth() * (0.12f + c * 0.42f), area.getY() + 18.0f, colW, area.getHeight() - 42.0f);
        g.setColour(juce::Colour(0xff060b12)); g.fillRoundedRectangle(col, 3.0f);
        const float db = vals[c] > 1.0e-6f ? juce::Decibels::gainToDecibels(vals[c]) : -60.0f;
        const int count = juce::jlimit(0, 24, (int)juce::jmap(db, -60.0f, 0.0f, 0.0f, 24.0f));
        for (int s = 0; s < 24; ++s)
        {
            auto seg = juce::Rectangle<float>(col.getX() + 3, col.getBottom() - (float)(s + 1) * (col.getHeight() / 25.0f), col.getWidth() - 6, col.getHeight() / 25.0f - 2.0f);
            const auto colour = s > 20 ? juce::Colour(0xffd2513d) : s > 15 ? juce::Colour(0xffc7a04d) : juce::Colour(0xff67aa79);
            g.setColour(s < count ? colour : colour.withAlpha(0.13f)); g.fillRoundedRectangle(seg, 1.0f);
        }
        g.setColour(juce::Colour(0xffd9c99d)); g.setFont(juce::Font(10.0f));
        g.drawText(c == 0 ? "L" : "R", col.toNearestInt().removeFromBottom(15), juce::Justification::centred);
    }
    g.setColour(juce::Colour(0xffd9c99d)); g.setFont(juce::Font(10.0f));
    g.drawText("-60.0 dB", getLocalBounds().removeFromBottom(17), juce::Justification::centred);
}
