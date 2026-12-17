#include "Controls.h"

#include <Le960Assets.h>

#include <cmath>

namespace le960::ui
{
MetalBackground::MetalBackground()
{
    setInterceptsMouseClicks (false, false);
}

void MetalBackground::drawScrew (juce::Graphics& g, juce::Point<float> centre, float radius,
                                 float slotAngle)
{
    auto bounds = juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre);
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.fillEllipse (bounds.expanded (2.0f).translated (1.2f, 2.2f));

    juce::ColourGradient rim (juce::Colour (0xff969c97), bounds.getTopLeft(),
                              juce::Colour (0xff242829), bounds.getBottomRight(), false);
    rim.addColour (0.45, juce::Colour (0xff515756));
    g.setGradientFill (rim);
    g.fillEllipse (bounds);
    g.setColour (juce::Colours::black.withAlpha (0.75f));
    g.drawEllipse (bounds, 0.8f);

    auto inner = bounds.reduced (radius * 0.23f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a5050), inner.getTopLeft(),
                                              juce::Colour (0xff777d78), inner.getBottomRight(), false));
    g.fillEllipse (inner);

    const auto direction = juce::Point<float> (std::cos (slotAngle), std::sin (slotAngle));
    const auto start = centre - direction * (radius * 0.62f);
    const auto end = centre + direction * (radius * 0.62f);
    g.setColour (juce::Colours::black.withAlpha (0.82f));
    g.drawLine ({ start, end }, radius * 0.24f);
    g.setColour (juce::Colours::white.withAlpha (0.16f));
    g.drawLine ({ start.translated (0.0f, 1.0f), end.translated (0.0f, 1.0f) }, 0.75f);
}

void MetalBackground::rebuildTexture()
{
    if (getWidth() <= 0 || getHeight() <= 0)
        return;

    juce::Random random (0x960c0de);
    juce::Image noise (juce::Image::ARGB, 384, 384, true);

    for (int y = 0; y < noise.getHeight(); ++y)
    {
        const auto brush = random.nextInt (5) - 2;
        for (int x = 0; x < noise.getWidth(); ++x)
        {
            const auto variation = random.nextInt (7) - 3 + brush;
            noise.setPixelAt (x, y, juce::Colour::fromRGB (
                static_cast<juce::uint8> (46 + variation),
                static_cast<juce::uint8> (50 + variation),
                static_cast<juce::uint8> (51 + variation)));
        }
    }

    texture = juce::Image (juce::Image::ARGB, getWidth(), getHeight(), true);
    juce::Graphics g (texture);
    g.setTiledImageFill (noise, 0, 0, 1.0f);
    g.fillAll();

    juce::ColourGradient shade (juce::Colours::white.withAlpha (0.045f), 0.0f, 0.0f,
                                juce::Colours::black.withAlpha (0.28f), 0.0f,
                                static_cast<float> (getHeight()), false);
    shade.addColour (0.16, juce::Colours::transparentBlack);
    shade.addColour (0.72, juce::Colours::black.withAlpha (0.08f));
    g.setGradientFill (shade);
    g.fillAll();

    // Soft oxidation stains, kept subtle so calibration legends stay readable.
    for (int stain = 0; stain < 12; ++stain)
    {
        const auto centre = juce::Point<float> (random.nextFloat() * getWidth(),
                                                 random.nextFloat() * getHeight());
        const auto radius = 50.0f + random.nextFloat() * 160.0f;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0x0913100d), centre,
                                                  juce::Colours::transparentBlack,
                                                  centre.translated (radius, 0.0f), true));
        g.fillEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 1.2f).withCentre (centre));
    }

    // Hairline scratches and rub marks in the painted steel.
    for (int scratch = 0; scratch < 260; ++scratch)
    {
        const auto start = juce::Point<float> (random.nextFloat() * getWidth(),
                                                random.nextFloat() * getHeight());
        const auto length = 2.0f + random.nextFloat() * 34.0f;
        const auto angle = (random.nextFloat() - 0.5f) * 0.34f;
        const auto end = start.translated (std::cos (angle) * length, std::sin (angle) * length);
        const auto bright = random.nextBool();
        g.setColour (bright ? juce::Colours::white.withAlpha (0.025f + random.nextFloat() * 0.04f)
                            : juce::Colours::black.withAlpha (0.05f + random.nextFloat() * 0.06f));
        g.drawLine ({ start, end }, random.nextFloat() < 0.9f ? 0.55f : 1.0f);
    }

    // Paint loss around the outside edge.
    for (int chip = 0; chip < 110; ++chip)
    {
        const auto horizontal = random.nextBool();
        const auto x = horizontal ? random.nextFloat() * getWidth()
                                  : (random.nextBool() ? 5.0f + random.nextFloat() * 5.0f
                                                       : getWidth() - 5.0f - random.nextFloat() * 5.0f);
        const auto y = horizontal ? (random.nextBool() ? 5.0f + random.nextFloat() * 5.0f
                                                       : getHeight() - 5.0f - random.nextFloat() * 5.0f)
                                  : random.nextFloat() * getHeight();
        g.setColour (juce::Colour (0xff8a8d84).withAlpha (0.12f + random.nextFloat() * 0.20f));
        g.fillEllipse (x, y, 0.7f + random.nextFloat() * 2.0f, 0.5f + random.nextFloat());
    }

    g.setColour (juce::Colours::black.withAlpha (0.85f));
    g.drawRect (texture.getBounds(), 3);
    g.setColour (juce::Colour (0xff787e78).withAlpha (0.32f));
    g.drawRect (texture.getBounds().reduced (5), 1);
}

void MetalBackground::paint (juce::Graphics& g)
{
    if (! texture.isValid() || texture.getWidth() != getWidth() || texture.getHeight() != getHeight())
        rebuildTexture();

    g.drawImageAt (texture, 0, 0);

    const auto left = juce::Rectangle<float> (24.0f, 91.0f, 174.0f, 597.0f);
    g.setColour (juce::Colours::black.withAlpha (0.27f));
    g.fillRoundedRectangle (left, 3.0f);
    g.setColour (juce::Colour (0xffa2a69d).withAlpha (0.64f));
    g.drawRoundedRectangle (left, 3.0f, 1.2f);
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.drawRoundedRectangle (left.reduced (3.0f), 2.0f, 0.8f);

    // Slight circular rub marks around frequently used controls.
    juce::Random wear (0x1960);
    for (int column = 0; column < 8; ++column)
    {
        const auto centreX = 280.0f + column * 119.0f;
        for (int row = 0; row < 4; ++row)
        {
            const auto centreY = row < 3 ? 174.0f + row * 133.0f : 574.0f;
            juce::Path rub;
            const auto start = wear.nextFloat() * 2.0f;
            rub.addCentredArc (centreX, centreY, row < 3 ? 48.0f : 54.0f,
                               row < 3 ? 48.0f : 54.0f, 0.0f, start, start + 0.35f, true);
            g.setColour (juce::Colours::white.withAlpha (0.025f));
            g.strokePath (rub, juce::PathStrokeType (2.0f));
        }
    }

    constexpr std::array<juce::Point<float>, 8> screws {
        juce::Point<float> { 18.0f, 18.0f }, { 1482.0f, 18.0f },
        { 18.0f, 772.0f }, { 1482.0f, 772.0f },
        { 211.0f, 51.0f }, { 1185.0f, 51.0f },
        { 211.0f, 711.0f }, { 1185.0f, 711.0f }
    };

    for (size_t index = 0; index < screws.size(); ++index)
        drawScrew (g, screws[index], index < 4 ? 9.0f : 8.0f, 0.3f + index * 0.71f);
}

StageLamps::StageLamps()
{
    setInterceptsMouseClicks (false, false);
}

void StageLamps::setState (int step, bool isRunning)
{
    step = juce::jlimit (0, 7, step);
    if (current == step && running == isRunning)
        return;

    current = step;
    running = isRunning;
    repaint();
}

void StageLamps::paint (juce::Graphics& g)
{
    const auto columnWidth = static_cast<float> (getWidth()) / 8.0f;

    for (int step = 0; step < 8; ++step)
    {
        const auto centre = juce::Point<float> (columnWidth * (step + 0.5f), getHeight() * 0.5f);
        const auto active = step == current;
        auto led = juce::Rectangle<float> (12.0f, 12.0f).withCentre (centre);

        if (active)
        {
            const auto glow = running ? juce::Colour (0xffff3e25) : juce::Colour (0xffe88a34);
            for (int halo = 5; halo >= 1; --halo)
            {
                g.setColour (glow.withAlpha (0.022f * (6 - halo)));
                g.fillEllipse (led.expanded (static_cast<float> (halo) * 1.8f));
            }
        }

        g.setColour (juce::Colours::black.withAlpha (0.65f));
        g.fillEllipse (led.expanded (1.6f).translated (0.5f, 1.0f));
        g.setColour (juce::Colour (0xff555b57));
        g.drawEllipse (led.expanded (1.1f), 0.8f);
        g.setColour (active ? (running ? juce::Colour (0xffff4b2e) : juce::Colour (0xffef9a45))
                            : juce::Colour (0xff55150f));
        g.fillEllipse (led.reduced (1.2f));
        g.setColour (juce::Colours::white.withAlpha (active ? 0.38f : 0.10f));
        g.fillEllipse (juce::Rectangle<float> (3.2f, 2.2f).withCentre (centre.translated (-1.6f, -2.0f)));
    }
}

BrandMark::BrandMark()
{
    logo = juce::ImageFileFormat::loadFrom (Le960Assets::onctom_logo_png,
                                             Le960Assets::onctom_logo_pngSize);
    setInterceptsMouseClicks (false, false);
}

void BrandMark::paint (juce::Graphics& g)
{
    if (logo.isValid())
        g.drawImageWithin (logo, 0, 0, getWidth(), getHeight(), juce::RectanglePlacement::centred);
}
} // namespace le960::ui
