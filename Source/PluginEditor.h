#pragma once

#include "PluginProcessor.h"
#include "ui/Controls.h"
#include "ui/Le960LookAndFeel.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace le960
{
class Le960Panel final : public juce::Component, private juce::Timer
{
public:
    static constexpr int designWidth = 1500;
    static constexpr int designHeight = 790;

    explicit Le960Panel (Le960AudioProcessor&);
    ~Le960Panel() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    Le960AudioProcessor& processor;
    ui::Le960LookAndFeel lookAndFeel;
    juce::TooltipWindow tooltipWindow;
    ui::MetalBackground background;
    ui::StageLamps stageLamps;
    ui::BrandMark brandMark;

    std::array<std::array<juce::Slider, numSteps>, numRows> valueSliders;
    std::array<std::array<juce::Label, numSteps>, numRows> valueLabels;
    std::array<std::array<std::unique_ptr<SliderAttachment>, numSteps>, numRows> valueAttachments;

    std::array<juce::Slider, numSteps> modeSliders;
    std::array<std::unique_ptr<SliderAttachment>, numSteps> modeAttachments;
    std::array<juce::TextButton, numSteps> setButtons;

    std::array<juce::Slider, numRows> rangeSliders;
    std::array<std::unique_ptr<SliderAttachment>, numRows> rangeAttachments;

    juce::Slider clockRangeSlider, vernierSlider;
    std::unique_ptr<SliderAttachment> clockRangeAttachment, vernierAttachment;
    juce::ToggleButton oscillatorButton, hostSyncButton, thirdTimingButton;
    std::unique_ptr<ButtonAttachment> oscillatorAttachment, hostSyncAttachment, thirdTimingAttachment;
    juce::TextButton shiftButton;

    juce::ComboBox divisionBox, channelBox, rootBox;
    std::unique_ptr<ComboBoxAttachment> divisionAttachment, channelAttachment, rootAttachment;
    juce::Slider velocitySlider, gateSlider;
    std::unique_ptr<SliderAttachment> velocityAttachment, gateAttachment;

    juce::Label clockReadout, velocityReadout, gateReadout, statusReadout;
    std::vector<std::unique_ptr<juce::Label>> staticLabels;

    juce::Label* addLabel (const juce::String& text, juce::Rectangle<int> bounds,
                           float size = 17.0f, juce::Justification justification = juce::Justification::centred,
                           ui::FontWeight weight = ui::FontWeight::medium,
                           juce::Colour colour = juce::Colour (0xffd2d2c7));
    void setupRotary (juce::Slider&, const juce::String& parameterID, const juce::String& kind,
                      std::unique_ptr<SliderAttachment>& attachment);
    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Le960Panel)
};

class Le960AudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit Le960AudioProcessorEditor (Le960AudioProcessor&);
    ~Le960AudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    Le960Panel panel;
    juce::ComponentBoundsConstrainer constrainer;
    juce::ResizableCornerComponent resizer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Le960AudioProcessorEditor)
};
} // namespace le960
