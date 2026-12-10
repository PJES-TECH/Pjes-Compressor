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

juce::Font PjesLookAndFeel::getTextButtonFont(
    juce::TextButton&, int buttonHeight)
{
    return juce::Font(juce::jmax(5.0f, buttonHeight * 0.36f),
                      juce::Font::bold);
}

void PjesLookAndFeel::drawToggleButton(
    juce::Graphics& g, juce::ToggleButton& button,
    bool highlighted, bool down)
{
    const float fontSize = juce::jmax(
        5.0f, static_cast<float>(button.getHeight()) * 0.39f);
    const float tickWidth = fontSize * 1.1f;

    drawTickBox(g, button, 4.0f,
        (static_cast<float>(button.getHeight()) - tickWidth) * 0.5f,
        tickWidth, tickWidth,
        button.getToggleState(), button.isEnabled(), highlighted, down);

    g.setColour(button.findColour(juce::ToggleButton::textColourId)
        .withMultipliedAlpha(button.isEnabled() ? 1.0f : 0.5f));
    g.setFont(juce::Font(fontSize, juce::Font::bold));

    auto textArea = button.getLocalBounds()
        .withTrimmedLeft(juce::roundToInt(tickWidth) + 10)
        .withTrimmedRight(2);

    g.drawFittedText(button.getButtonText(), textArea,
                     juce::Justification::centred, 1);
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
    const auto area = getLocalBounds().toFloat();
    if (area.getWidth() < 2.0f || area.getHeight() < 2.0f)
        return;

    const float scale = juce::jlimit(
        0.55f, 2.0f, juce::jmin(area.getWidth() / 190.0f,
                                area.getHeight() / 90.0f));

    if (kind == Kind::GainReduction)
    {
        const float border = juce::jmax(1.0f, 2.0f * scale);
        auto face = area.reduced(border + 1.0f, border + 1.0f);

        g.setColour(juce::Colour(0xff5e4a2d));
        g.fillRoundedRectangle(area, 5.0f * scale);

        juce::ColourGradient brass(
            juce::Colour(0xffead6a2), area.getX(), area.getY(),
            juce::Colour(0xff886638), area.getRight(), area.getBottom(), false);
        g.setGradientFill(brass);
        g.fillRoundedRectangle(area.reduced(1.0f), 5.0f * scale);

        g.setColour(juce::Colour(0xffeee7d1));
        g.fillRoundedRectangle(face, 3.0f * scale);

        const float topBand = face.getHeight() * 0.25f;
        const float pivotY = face.getBottom() - face.getHeight() * 0.13f;
        const float needleLength = juce::jmax(
            5.0f, juce::jmin(face.getWidth() * 0.39f,
                             face.getHeight() * 0.43f));

        // Curved gain-reduction scale.
        g.setColour(juce::Colour(0xff64543a));
        g.setFont(juce::Font(juce::jmax(5.0f, 7.0f * scale),
                             juce::Font::bold));

        const char* scaleLabels[] = { "0", "5", "10", "15", "20" };

        for (int i = 0; i < 5; ++i)
        {
            const float fraction = static_cast<float>(i) / 4.0f;
            const float x = face.getX() + face.getWidth() *
                (0.12f + fraction * 0.76f);
            const float angle = juce::jmap(fraction, 3.75f, 5.67f);

            const auto inner = juce::Point<float>(
                face.getCentreX(), pivotY).getPointOnCircumference(
                    needleLength * 0.83f, angle);
            const auto outer = juce::Point<float>(
                face.getCentreX(), pivotY).getPointOnCircumference(
                    needleLength, angle);

            g.drawLine(inner.x, inner.y, outer.x, outer.y,
                       juce::jmax(0.7f, scale));

            g.drawText(scaleLabels[i],
                       juce::Rectangle<int>(
                           juce::roundToInt(x - 7.0f * scale),
                           juce::roundToInt(face.getY() + 1.0f),
                           juce::roundToInt(14.0f * scale),
                           juce::roundToInt(topBand)),
                       juce::Justification::centred);
        }

        g.setColour(juce::Colour(0xff343e43));
        g.setFont(juce::Font(juce::jmax(6.0f, 9.0f * scale),
                             juce::Font::bold));
        g.drawText("GR",
                   face.withY(face.getY() + topBand)
                       .withHeight(face.getHeight() * 0.25f).toNearestInt(),
                   juce::Justification::centred);

        const float needleAngle = juce::jmap(
            juce::jlimit(0.0f, 20.0f, displayedReduction),
            0.0f, 20.0f, 3.75f, 5.67f);

        const juce::Point<float> pivot(face.getCentreX(), pivotY);
        juce::Path needle;
        needle.startNewSubPath(pivot);
        needle.lineTo(pivot.getPointOnCircumference(
            needleLength, needleAngle));

        g.setColour(juce::Colour(0xff2f2921));
        g.strokePath(needle, juce::PathStrokeType(
            juce::jmax(1.0f, 1.5f * scale)));

        const float hub = juce::jmax(3.0f, 4.0f * scale);
        g.fillEllipse(pivot.x - hub, pivot.y - hub, hub * 2.0f, hub * 2.0f);
        return;
    }

    const float vals[2] { displayedLeft, displayedRight };
    const float maxLevel = juce::jmax(vals[0], vals[1]);
    const float db = maxLevel > 1.0e-6f
        ? juce::jlimit(-60.0f, 12.0f,
                       juce::Decibels::gainToDecibels(maxLevel))
        : -60.0f;

    const float headerHeight = juce::jmax(8.0f, area.getHeight() * 0.17f);
    const float footerHeight = juce::jmax(8.0f, area.getHeight() * 0.18f);
    const float gap = juce::jmax(2.0f, area.getWidth() * 0.06f);
    const float colWidth = (area.getWidth() - gap * 3.0f) * 0.5f;
    const float barTop = area.getY() + headerHeight;
    const float barBottom = area.getBottom() - footerHeight;
    const float barHeight = juce::jmax(1.0f, barBottom - barTop);

    for (int c = 0; c < 2; ++c)
    {
        const float colX = area.getX() + gap + c * (colWidth + gap);
        const juce::Rectangle<float> col(
            colX, barTop, colWidth, barHeight);

        g.setColour(juce::Colour(0xff070b10));
        g.fillRoundedRectangle(col, 2.0f);

        const float channelDb = vals[c] > 1.0e-6f
            ? juce::Decibels::gainToDecibels(vals[c])
            : -60.0f;

        const int segments = juce::jlimit(
            6, 24, juce::roundToInt(barHeight / 2.2f));

        const int count = juce::jlimit(
            0, segments,
            juce::roundToInt(juce::jmap(
                channelDb, -60.0f, 0.0f, 0.0f,
                static_cast<float>(segments))));

        const float segmentHeight = barHeight / segments;
        const float inset = juce::jmin(2.0f, colWidth * 0.12f);

        for (int s = 0; s < segments; ++s)
        {
            const auto seg = juce::Rectangle<float>(
                col.getX() + inset,
                col.getBottom() - (s + 1) * segmentHeight,
                juce::jmax(1.0f, col.getWidth() - inset * 2.0f),
                juce::jmax(0.7f, segmentHeight - 0.8f));

            const float fraction = static_cast<float>(s) / segments;
            const juce::Colour colour = fraction > 0.82f
                ? juce::Colour(0xffe35c43)
                : fraction > 0.62f
                    ? juce::Colour(0xffd7c06b)
                    : juce::Colour(0xff65c596);

            g.setColour(s < count ? colour : colour.withAlpha(0.14f));
            g.fillRoundedRectangle(seg, 0.8f);
        }

        g.setColour(juce::Colour(0xffd7bd82));
        g.setFont(juce::Font(juce::jmax(5.0f, 7.0f * scale),
                             juce::Font::bold));
        g.drawText(c == 0 ? "L" : "R",
                   juce::Rectangle<int>(
                       juce::roundToInt(colX),
                       juce::roundToInt(area.getY()),
                       juce::roundToInt(colWidth),
                       juce::roundToInt(headerHeight)),
                   juce::Justification::centred);
    }

    g.setColour(juce::Colour(0xffead69e));
    g.setFont(juce::Font(juce::jmax(5.0f, 7.0f * scale),
                         juce::Font::bold));
    g.drawText(juce::String(db, 1) + " dB",
               juce::Rectangle<int>(
                   juce::roundToInt(area.getX()),
                   juce::roundToInt(barBottom),
                   juce::roundToInt(area.getWidth()),
                   juce::roundToInt(footerHeight)),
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
