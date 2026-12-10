#include "LookAndFeel.h"

PjesLookAndFeel::PjesLookAndFeel()
{
    setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffead69e));
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffd6b66f));
    setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff17253a));
    setColour(juce::ComboBox::textColourId, juce::Colour(0xffead69e));
    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff111c2d));
    setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff9b8a5e));
}

void PjesLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h,
                                       float pos, float start, float end, juce::Slider&)
{
    auto bounds = juce::Rectangle<float>((float)x, (float)y, (float)w, (float)h).reduced(6.0f);
    const float d = juce::jmin(bounds.getWidth(), bounds.getHeight());
    bounds = bounds.withSizeKeepingCentre(d, d);

    g.setColour(juce::Colour(0xff080d15).withAlpha(0.95f));
    g.fillEllipse(bounds.translated(2.0f, 3.0f));

    g.setColour(juce::Colour(0xffb6c0c7));
    g.drawEllipse(bounds.expanded(3.0f), 2.0f);

    const float tickRadius = d * 0.43f;
    for (int i = 0; i <= 20; ++i)
    {
        const float a = start + (end - start) * (float)i / 20.0f;
        const auto p1 = bounds.getCentre().getPointOnCircumference(tickRadius, a);
        const auto p2 = bounds.getCentre().getPointOnCircumference(tickRadius + (i % 5 == 0 ? 7.0f : 4.0f), a);
        g.setColour(juce::Colour(i % 5 == 0 ? 0xffe2c98b : 0xff9ba7af));
        g.drawLine(p1.x, p1.y, p2.x, p2.y, i % 5 == 0 ? 1.5f : 1.0f);
    }

    juce::ColourGradient cap(juce::Colour(0xfff1dda8), bounds.getX(), bounds.getY(),
                             juce::Colour(0xffa98a4c), bounds.getRight(), bounds.getBottom(), false);
    g.setGradientFill(cap);
    g.fillEllipse(bounds.reduced(d * 0.10f));

    g.setColour(juce::Colour(0xfff0d99a).withAlpha(0.72f));
    g.drawEllipse(bounds.reduced(d * 0.10f), 1.0f);

    const float angle = start + pos * (end - start);
    const auto centre = bounds.getCentre();
    juce::Path pointer;
    pointer.addRoundedRectangle(-1.8f, -d * 0.34f, 3.6f, d * 0.28f, 1.2f);
    g.setColour(juce::Colour(0xff2a2115));
    g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
}

void PjesLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h,
                                       float, float, float pos, juce::Slider::SliderStyle,
                                       juce::Slider&)
{
    auto r = juce::Rectangle<float>((float)x, (float)y, (float)w, (float)h).reduced(7.0f, 4.0f);
    g.setColour(juce::Colour(0xff080e17));
    g.fillRoundedRectangle(r, 5.0f);

    g.setColour(juce::Colour(0xff9e8046));
    g.drawRoundedRectangle(r, 5.0f, 1.0f);

    const float cx = r.getCentreX();
    g.setColour(juce::Colour(0xffd5c8a1));
    g.fillRoundedRectangle(cx - 10.0f, pos - 7.0f, 20.0f, 14.0f, 7.0f);
    g.setColour(juce::Colour(0xff8d7040));
    g.drawRoundedRectangle(cx - 10.0f, pos - 7.0f, 20.0f, 14.0f, 7.0f, 1.0f);
}

void PjesLookAndFeel::drawComboBox(juce::Graphics& g, int w, int h, bool, int, int,
                                   int, int, juce::ComboBox&)
{
    auto r = juce::Rectangle<float>(0, 0, (float)w, (float)h);
    g.setColour(juce::Colour(0xff101a2b));
    g.fillRoundedRectangle(r, 5.0f);
    g.setColour(juce::Colour(0xff9c8a5b));
    g.drawRoundedRectangle(r.reduced(0.5f), 5.0f, 1.0f);
    juce::Path arrow;
    arrow.addTriangle((float)w - 21.0f, (float)h * 0.40f,
                      (float)w - 9.0f, (float)h * 0.40f,
                      (float)w - 15.0f, (float)h * 0.62f);
    g.setColour(juce::Colour(0xffdbbd78));
    g.fillPath(arrow);
}

PjesMeter::PjesMeter(Kind k, std::atomic<float>* a, std::atomic<float>* b)
    : kind(k), left(a), right(b) {}

void PjesMeter::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();

    if (kind == Kind::GainReduction)
    {
        auto face = area.reduced(6.0f, 8.0f);
        g.setColour(juce::Colour(0xff5e4a2d));
        g.fillRoundedRectangle(area.expanded(4.0f), 10.0f);
        juce::ColourGradient brass(juce::Colour(0xffead6a2), area.getX(), 0,
                                   juce::Colour(0xff886638), area.getRight(), 0, false);
        g.setGradientFill(brass);
        g.fillRoundedRectangle(area.reduced(1.0f), 8.0f);

        g.setColour(juce::Colour(0xffeee7d1));
        g.fillRoundedRectangle(face, 5.0f);

        g.setColour(juce::Colour(0xff64543a));
        g.setFont(juce::Font(11.0f, juce::Font::bold));
        g.drawText("0        5        10        15        20 dB",
                   juce::Rectangle<int>(juce::roundToInt(face.getX() + 8), juce::roundToInt(face.getY() + 18),
                                        juce::roundToInt(face.getWidth() - 16), 24),
                   juce::Justification::centred);

        g.setColour(juce::Colour(0xff343e43));
        g.setFont(juce::Font(24.0f, juce::Font::bold));
        g.drawText("VU", face.withY(face.getY() + face.getHeight() * 0.58f)
                       .withHeight(34.0f).toNearestInt(),
                   juce::Justification::centred);

        const float needleAngle = juce::jmap(displayedReduction, 0.0f, 20.0f, 3.75f, 5.67f);
        const auto pivot = juce::Point<float>(face.getCentreX(), face.getBottom() - 17.0f);
        const float needleLength = juce::jmin(face.getWidth() * 0.42f, face.getHeight() - 35.0f);
        juce::Path needle;
        needle.startNewSubPath(pivot);
        needle.lineTo(pivot.getPointOnCircumference(needleLength, needleAngle));
        g.setColour(juce::Colour(0xff2f2921));
        g.strokePath(needle, juce::PathStrokeType(2.2f));
        g.fillEllipse(pivot.x - 4.0f, pivot.y - 4.0f, 8.0f, 8.0f);
        return;
    }

    const float vals[2] { displayedLeft, displayedRight };

    const float maxLevel = juce::jmax(vals[0], vals[1]);
    const float db = maxLevel > 1.0e-6f
        ? juce::jlimit(-60.0f, 12.0f, juce::Decibels::gainToDecibels(maxLevel))
        : -60.0f;

    for (int c = 0; c < 2; ++c)
    {
        auto col = juce::Rectangle<float>(area.getX() + (c == 0 ? 4.0f : area.getWidth() * 0.54f),
                                          area.getY() + 24.0f,
                                          area.getWidth() * 0.36f,
                                          area.getHeight() - 58.0f);
        g.setColour(juce::Colour(0xff070b10));
        g.fillRoundedRectangle(col, 4.0f);

        const float channelDb = vals[c] > 1.0e-6f
            ? juce::Decibels::gainToDecibels(vals[c])
            : -60.0f;
        const int count = juce::jlimit(0, 24,
            juce::roundToInt(juce::jmap(channelDb, -60.0f, 0.0f, 0.0f, 24.0f)));

        for (int s = 0; s < 24; ++s)
        {
            auto seg = juce::Rectangle<float>(
                col.getX() + 3.0f,
                col.getBottom() - (float)(s + 1) * (col.getHeight() / 25.0f),
                col.getWidth() - 6.0f,
                col.getHeight() / 25.0f - 2.0f);
            juce::Colour colour = s >= 20 ? juce::Colour(0xffe35c43)
                                : s >= 15 ? juce::Colour(0xffd7c06b)
                                : juce::Colour(0xff65c596);
            g.setColour(s < count ? colour : colour.withAlpha(0.14f));
            g.fillRoundedRectangle(seg, 1.0f);
        }

        g.setColour(juce::Colour(0xffd7bd82));
        g.setFont(juce::Font(9.0f, juce::Font::bold));
        g.drawText(c == 0 ? "L" : "R",
                   juce::Rectangle<int>(juce::roundToInt(col.getX()), juce::roundToInt(area.getY() + 7.0f),
                                        juce::roundToInt(col.getWidth()), 14),
                   juce::Justification::centred);
    }

    g.setColour(juce::Colour(0xffead69e));
    g.setFont(juce::Font(9.0f, juce::Font::bold));
    g.drawText(juce::String(db, 1) + " dB",
               juce::Rectangle<int>(getLocalBounds().getX(), getLocalBounds().getBottom() - 20,
                                    getWidth(), 16),
               juce::Justification::centred);
}

void PjesMeter::advanceBallistics(float deltaSeconds)
{
    const float dt = juce::jlimit(0.0f, 0.05f, deltaSeconds);
    if (kind != Kind::GainReduction)
    {
        const float targetLeft = left ? left->load(std::memory_order_relaxed) : 0.0f;
        const float targetRight = right ? right->load(std::memory_order_relaxed) : 0.0f;
        const float release = std::exp(-dt / 0.28f);
        displayedLeft = targetLeft >= displayedLeft
            ? targetLeft : targetLeft + (displayedLeft - targetLeft) * release;
        displayedRight = targetRight >= displayedRight
            ? targetRight : targetRight + (displayedRight - targetRight) * release;
        return;
    }

    if (reduction == nullptr)
        return;
    const float target = juce::jlimit(0.0f, 20.0f, reduction->load(std::memory_order_relaxed));
    constexpr float angularFrequency = 10.0f;
    constexpr float damping = 0.72f;
    needleVelocity += ((target - displayedReduction) * angularFrequency * angularFrequency
        - 2.0f * damping * angularFrequency * needleVelocity) * dt;
    displayedReduction = juce::jlimit(0.0f, 20.0f, displayedReduction + needleVelocity * dt);
}
