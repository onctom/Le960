#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace le960::ui
{
class MetalBackground final : public juce::Component
{
public:
    MetalBackground();
    void paint (juce::Graphics&) override;

    static void drawScrew (juce::Graphics&, juce::Point<float> centre, float radius,
                           float slotAngle = 0.0f);

private:
    juce::Image texture;
    void rebuildTexture();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MetalBackground)
};

class StageLamps final : public juce::Component
{
public:
    StageLamps();
    void setState (int step, bool running);
    void paint (juce::Graphics&) override;

private:
    int current = 0;
    bool running = false;
};

class BrandMark final : public juce::Component
{
public:
    BrandMark();
    void paint (juce::Graphics&) override;

private:
    juce::Image logo;
};
} // namespace le960::ui
