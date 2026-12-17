#include "Le960LookAndFeel.h"

#include <Le960Assets.h>

#include <cmath>

namespace le960::ui
{
namespace
{
juce::Typeface::Ptr loadTypeface (const void* data, size_t size)
{
    return juce::Typeface::createSystemTypefaceFor (data, size);
}

juce::Colour metalLight() { return juce::Colour (0xffb7bcb9); }
juce::Colour metalDark() { return juce::Colour (0xff16191a); }

void fillEllipseGradient (juce::Graphics& g, juce::Rectangle<float> bounds,
                          juce::Colour start, juce::Colour end)
{
    g.setGradientFill (juce::ColourGradient (start, bounds.getTopLeft(), end,
                                              bounds.getBottomRight(), false));
    g.fillEllipse (bounds);
}
} // namespace

Le960LookAndFeel::Le960LookAndFeel()
{
    setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffddd9cc));
    setColour (juce::Slider::thumbColourId, metalLight());
    setColour (juce::Slider::trackColourId, juce::Colour (0xff8f9692));
    setColour (juce::Label::textColourId, juce::Colour (0xffd8d7cd));
    setColour (juce::ComboBox::textColourId, juce::Colour (0xffe4e1d6));
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff171a1b));
    setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff626966));
    setColour (juce::ComboBox::arrowColourId, juce::Colour (0xffc9c8bd));
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff202425));
    setColour (juce::PopupMenu::textColourId, juce::Colour (0xffe2e0d5));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff66514a));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xf51c2021));
    setColour (juce::TooltipWindow::textColourId, juce::Colour (0xffefede2));
    setColour (juce::TooltipWindow::outlineColourId, juce::Colour (0xff737975));
}

juce::Font Le960LookAndFeel::font (float height, FontWeight weight)
{
    static const auto regular = loadTypeface (Le960Assets::BarlowCondensedRegular_ttf,
                                               Le960Assets::BarlowCondensedRegular_ttfSize);
    static const auto medium = loadTypeface (Le960Assets::BarlowCondensedMedium_ttf,
                                              Le960Assets::BarlowCondensedMedium_ttfSize);
    static const auto semibold = loadTypeface (Le960Assets::BarlowCondensedSemiBold_ttf,
                                                Le960Assets::BarlowCondensedSemiBold_ttfSize);

    const auto selected = weight == FontWeight::regular ? regular
                        : weight == FontWeight::semibold ? semibold : medium;
    return juce::Font (juce::FontOptions (selected).withHeight (height));
}

void Le960LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float rotaryStartAngle,
                                         float rotaryEndAngle, juce::Slider& slider)
{
    const auto area = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                               static_cast<float> (width), static_cast<float> (height));
    const auto centre = area.getCentre();
    const auto radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
    const auto kind = slider.getProperties() ["kind"].toString();
    const auto discrete = kind == "mode" || kind == "range" || kind == "clock";
    const auto tickCount = kind == "mode" || kind == "range" ? 2 : kind == "clock" ? 5 : 30;
    const auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    g.setOpacity (slider.isEnabled() ? 1.0f : 0.42f);

    // Fine engraved calibration marks.
    for (int tick = 0; tick <= tickCount; ++tick)
    {
        const auto proportion = static_cast<float> (tick) / static_cast<float> (tickCount);
        const auto tickAngle = rotaryStartAngle + proportion * (rotaryEndAngle - rotaryStartAngle);
        const auto major = discrete || tick % 5 == 0;
        const auto inner = centre.getPointOnCircumference (radius * 0.91f, tickAngle);
        const auto outer = centre.getPointOnCircumference (radius * (major ? 0.99f : 0.965f), tickAngle);
        g.setColour (juce::Colours::black.withAlpha (0.75f));
        g.drawLine ({ inner, outer }, major ? 1.5f : 0.8f);
        g.setColour (juce::Colour (0xffa6aaa3).withAlpha (major ? 0.65f : 0.38f));
        g.drawLine ({ inner.translated (0.0f, 0.7f), outer.translated (0.0f, 0.7f) },
                    major ? 1.0f : 0.55f);
    }

    const auto bodyRadius = radius * (kind == "mode" ? 0.70f : 0.68f);
    const auto body = juce::Rectangle<float> (bodyRadius * 2.0f, bodyRadius * 2.0f).withCentre (centre);

    // Recess and deep, slightly offset physical shadow.
    for (int shadow = 5; shadow >= 1; --shadow)
    {
        const auto expansion = static_cast<float> (shadow) * 1.15f;
        g.setColour (juce::Colours::black.withAlpha (0.055f + 0.025f * (5 - shadow)));
        g.fillEllipse (body.expanded (expansion).translated (2.0f + shadow * 0.45f,
                                                              4.0f + shadow * 0.75f));
    }

    const auto bezel = body.expanded (radius * 0.065f);
    fillEllipseGradient (g, bezel, juce::Colour (0xff777e7c), juce::Colour (0xff090b0c));
    g.setColour (juce::Colours::black.withAlpha (0.85f));
    g.drawEllipse (bezel, 1.2f);

    fillEllipseGradient (g, body, juce::Colour (0xff515657), juce::Colour (0xff111415));

    // Knurled edge catches alternating light and dark.
    for (int segment = 0; segment < 64; ++segment)
    {
        const auto a = static_cast<float> (segment) * juce::MathConstants<float>::twoPi / 64.0f;
        const auto p1 = centre.getPointOnCircumference (bodyRadius * 0.88f, a);
        const auto p2 = centre.getPointOnCircumference (bodyRadius * 0.99f, a);
        const auto light = std::sin (a - 0.7f) > 0.0f;
        g.setColour (light ? juce::Colours::white.withAlpha (0.11f)
                           : juce::Colours::black.withAlpha (0.34f));
        g.drawLine ({ p1, p2 }, 0.85f);
    }

    // Turned, subtly conical top surface.
    auto top = body.reduced (bodyRadius * 0.15f);
    fillEllipseGradient (g, top, juce::Colour (0xff3d4243), juce::Colour (0xff1b1e1f));
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawEllipse (top.reduced (0.7f), 0.8f);

    // Pointer shadow and worn ivory paint.
    const auto pointerStart = centre.getPointOnCircumference (bodyRadius * 0.28f, angle);
    const auto pointerEnd = centre.getPointOnCircumference (bodyRadius * 0.84f, angle);
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.drawLine ({ pointerStart.translated (1.2f, 1.7f), pointerEnd.translated (1.2f, 1.7f) },
                 juce::jmax (2.0f, radius * 0.055f));
    g.setColour (juce::Colour (0xffe1dfd2));
    g.drawLine ({ pointerStart, pointerEnd }, juce::jmax (1.5f, radius * 0.038f));

    const auto capRadius = bodyRadius * (kind == "mode" ? 0.35f : 0.37f);
    const auto cap = juce::Rectangle<float> (capRadius * 2.0f, capRadius * 2.0f).withCentre (centre);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (cap.translated (1.0f, 2.0f));
    juce::ColourGradient capGradient (juce::Colour (0xffd2d5d0), cap.getTopLeft(),
                                      juce::Colour (0xff646b69), cap.getBottomRight(), false);
    capGradient.addColour (0.42, juce::Colour (0xffaab0ac));
    g.setGradientFill (capGradient);
    g.fillEllipse (cap);
    g.setColour (juce::Colours::black.withAlpha (0.52f));
    g.drawEllipse (cap, 0.8f);
    g.setColour (juce::Colours::white.withAlpha (0.27f));
    g.drawEllipse (cap.reduced (1.2f), 0.65f);

    if (slider.isMouseOverOrDragging())
    {
        g.setColour (juce::Colour (0xffe5dcc7).withAlpha (0.18f));
        g.drawEllipse (bezel.expanded (1.5f), 1.0f);
    }

    g.setOpacity (1.0f);
}

void Le960LookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float, float,
                                         juce::Slider::SliderStyle, juce::Slider& slider)
{
    const auto track = juce::Rectangle<float> (static_cast<float> (x),
                                                static_cast<float> (y) + height * 0.5f - 3.0f,
                                                static_cast<float> (width), 6.0f);
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.fillRoundedRectangle (track, 3.0f);
    g.setColour (juce::Colour (0xff6c7370));
    g.drawRoundedRectangle (track, 3.0f, 0.7f);

    const auto fill = track.withRight (sliderPos).reduced (1.5f);
    g.setColour (juce::Colour (0xffa9a79b));
    g.fillRoundedRectangle (fill, 1.5f);

    const auto thumb = juce::Rectangle<float> (18.0f, 18.0f).withCentre ({ sliderPos, track.getCentreY() });
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (thumb.translated (1.0f, 2.0f));
    fillEllipseGradient (g, thumb, metalLight(), metalDark());
    g.setColour (slider.isMouseOverOrDragging() ? juce::Colours::white.withAlpha (0.6f)
                                                : juce::Colours::black.withAlpha (0.7f));
    g.drawEllipse (thumb, 0.8f);
}

void Le960LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                             const juce::Colour&, bool highlighted, bool down)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (2.0f);
    const auto on = button.getToggleState();

    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.fillEllipse (bounds.expanded (2.5f).translated (1.5f, 3.0f));
    fillEllipseGradient (g, bounds.expanded (1.7f), juce::Colour (0xff858b87),
                         juce::Colour (0xff171a1a));

    bounds.reduce (3.0f, 3.0f);
    const auto base = down ? juce::Colour (0xff75170f)
                    : on ? juce::Colour (0xffee3926) : juce::Colour (0xffb92318);
    juce::ColourGradient red (base.brighter (highlighted ? 0.42f : 0.25f),
                              bounds.getCentre().translated (-bounds.getWidth() * 0.2f,
                                                             -bounds.getHeight() * 0.25f),
                              base.darker (0.48f), bounds.getBottomRight(), true);
    g.setGradientFill (red);
    g.fillEllipse (bounds);
    g.setColour (juce::Colours::black.withAlpha (0.62f));
    g.drawEllipse (bounds, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (down ? 0.08f : 0.24f));
    g.fillEllipse (bounds.reduced (bounds.getWidth() * 0.15f).translated (-1.0f, -2.0f)
                       .withHeight (bounds.getHeight() * 0.36f));
}

void Le960LookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool)
{
    if (button.getButtonText().isEmpty())
        return;

    g.setFont (font (juce::jmin (18.0f, button.getHeight() * 0.42f), FontWeight::semibold));
    g.setColour (juce::Colour (0xffeee9dc));
    g.drawFittedText (button.getButtonText(), button.getLocalBounds(), juce::Justification::centred, 1);
}

void Le960LookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                         bool highlighted, bool down)
{
    const auto kind = button.getProperties() ["kind"].toString();
    auto bounds = button.getLocalBounds().toFloat();

    if (kind == "lamp")
    {
        const auto diameter = juce::jmin (bounds.getWidth(), bounds.getHeight()) - 3.0f;
        auto led = juce::Rectangle<float> (diameter, diameter).withCentre (bounds.getCentre());
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.fillEllipse (led.expanded (2.5f).translated (1.0f, 2.0f));
        fillEllipseGradient (g, led.expanded (1.5f), juce::Colour (0xff707673),
                             juce::Colour (0xff161919));
        led.reduce (3.0f, 3.0f);
        const auto on = button.getToggleState();
        if (on)
        {
            g.setColour (juce::Colour (0xffef3825).withAlpha (0.18f));
            g.fillEllipse (led.expanded (7.0f));
        }
        fillEllipseGradient (g, led, on ? juce::Colour (0xffff5a3c) : juce::Colour (0xff6c1a14),
                             on ? juce::Colour (0xffb7160e) : juce::Colour (0xff210806));
        g.setColour (juce::Colours::white.withAlpha (on ? 0.35f : 0.12f));
        g.fillEllipse (led.reduced (led.getWidth() * 0.22f).withHeight (led.getHeight() * 0.35f));
        return;
    }

    bounds = bounds.reduced (1.5f);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.fillRoundedRectangle (bounds.translated (1.0f, 2.0f), 3.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff656b68), bounds.getTopLeft(),
                                              juce::Colour (0xff171a1a), bounds.getBottomRight(), false));
    g.fillRoundedRectangle (bounds, 3.0f);
    auto inner = bounds.reduced (3.0f);
    g.setColour (juce::Colour (0xff090b0c));
    g.fillRoundedRectangle (inner, 2.0f);

    inner.reduce (2.0f, 2.0f);
    const auto on = button.getToggleState();
    auto rocker = on ? inner.withBottom (inner.getCentreY() + inner.getHeight() * 0.25f)
                     : inner.withTop (inner.getCentreY() - inner.getHeight() * 0.25f);
    if (down)
        rocker.translate (0.0f, 1.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (highlighted ? 0xff53595a : 0xff414647),
                                              rocker.getTopLeft(), juce::Colour (0xff181b1c),
                                              rocker.getBottomRight(), false));
    g.fillRoundedRectangle (rocker, 2.0f);
    g.setColour (on ? juce::Colour (0xffd6402b) : juce::Colour (0xff7a7e77));
    g.fillRoundedRectangle (rocker.getWidth() * 0.24f, 2.0f,
                            rocker.getWidth() * 0.52f, 2.0f, 1.0f);
}

void Le960LookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                     int, int, int, int, juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width),
                                                 static_cast<float> (height)).reduced (0.5f);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (bounds.translated (0.0f, 1.0f), 3.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff272c2d), bounds.getTopLeft(),
                                              juce::Colour (0xff121516), bounds.getBottomRight(), false));
    g.fillRoundedRectangle (bounds, 3.0f);
    g.setColour (box.isEnabled() ? juce::Colour (0xff646b67) : juce::Colour (0xff383c3a));
    g.drawRoundedRectangle (bounds, 3.0f, 0.8f);

    juce::Path arrow;
    const auto ax = width - 13.0f;
    const auto ay = height * 0.5f - 2.0f;
    arrow.addTriangle (ax - 3.0f, ay, ax + 3.0f, ay, ax, ay + 4.0f);
    g.setColour (juce::Colour (0xffc8c7bb));
    g.fillPath (arrow);
}

juce::Font Le960LookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return font (17.0f, FontWeight::medium);
}

void Le960LookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (7, 1, box.getWidth() - 22, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (juce::Justification::centredLeft);
}

void Le960LookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    g.fillAll (findColour (juce::PopupMenu::backgroundColourId));
    g.setColour (juce::Colour (0xff666d69));
    g.drawRect (0, 0, width, height, 1);
}

void Le960LookAndFeel::drawLabel (juce::Graphics& g, juce::Label& label)
{
    g.setFont (label.getFont());
    auto colour = label.findColour (juce::Label::textColourId);
    if (! label.isEnabled())
        colour = colour.withAlpha (0.4f);
    g.setColour (colour);
    g.drawFittedText (label.getText(), label.getLocalBounds(), label.getJustificationType(), 1);
}
} // namespace le960::ui
