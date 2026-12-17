#include "PluginEditor.h"

namespace le960
{
namespace
{
constexpr int mainX = 221;
constexpr int columnWidth = 119;
constexpr std::array<int, numRows> rowCentres { 174, 307, 440 };
constexpr int modeCentre = 574;
constexpr int rangeCentreX = 1324;

juce::String modeText (double value)
{
    switch (juce::roundToInt (value))
    {
        case skip: return "SKIP";
        case stop: return "STOP";
        default: return "NORMAL";
    }
}
} // namespace

Le960Panel::Le960Panel (Le960AudioProcessor& p)
    : processor (p), tooltipWindow (this, 650)
{
    setSize (designWidth, designHeight);
    setLookAndFeel (&lookAndFeel);

    addAndMakeVisible (background);
    background.setBounds (0, 0, designWidth, designHeight);

    addAndMakeVisible (stageLamps);
    stageLamps.setBounds (mainX, 99, columnWidth * numSteps, 24);

    addLabel ("Le960", { 660, 14, 180, 43 }, 42.0f, juce::Justification::centred,
              ui::FontWeight::semibold, juce::Colour (0xffe4e1d5));
    addLabel ("SEQUENTIAL CONTROLLER", { 540, 55, 420, 26 }, 22.0f,
              juce::Justification::centred, ui::FontWeight::medium, juce::Colour (0xffc2c4bb));

    for (int step = 0; step < numSteps; ++step)
    {
        const auto stepIndex = static_cast<size_t> (step);
        const auto centreX = mainX + columnWidth * step + columnWidth / 2;
        addLabel (juce::String (step + 1), { centreX - 25, 75, 50, 22 }, 20.0f);

        for (int row = 0; row < numRows; ++row)
        {
            const auto rowIndex = static_cast<size_t> (row);
            auto& slider = valueSliders[rowIndex][stepIndex];
            setupRotary (slider, ids::stepValue (row, step), "value", valueAttachments[rowIndex][stepIndex]);
            slider.setBounds (centreX - 46, rowCentres[rowIndex] - 46, 92, 92);
            slider.setName ("Step " + juce::String (step + 1) + " row " + juce::String (row + 1));
            slider.setTooltip (row == 0
                ? "Note output. Row range selects a 2, 4 or 8 octave span above the root note."
                : row == 1 ? "Independent MIDI CC 1 output for this stage."
                           : "Independent MIDI CC 74 output, or stage duration when third-row timing is on.");
            slider.textFromValueFunction = [this, row, step] (double value)
            {
                return SequencerEngine::valueText (processor.snapshot(), row, step,
                                                    static_cast<float> (value));
            };

            auto& label = valueLabels[rowIndex][stepIndex];
            addAndMakeVisible (label);
            label.setBounds (centreX - 52, rowCentres[rowIndex] + 47, 104, 21);
            label.setJustificationType (juce::Justification::centred);
            label.setFont (ui::Le960LookAndFeel::font (18.0f, ui::FontWeight::medium));
            label.setColour (juce::Label::textColourId, row == 0 ? juce::Colour (0xffe4ddca)
                                                                    : juce::Colour (0xffb7bcb5));
            label.setInterceptsMouseClicks (false, false);
        }

        auto& mode = modeSliders[stepIndex];
        setupRotary (mode, ids::stepMode (step), "mode", modeAttachments[stepIndex]);
        mode.setRange (0.0, 2.0, 1.0);
        mode.setBounds (centreX - 54, modeCentre - 54, 108, 108);
        mode.setName ("Step " + juce::String (step + 1) + " mode");
        mode.setTooltip ("SKIP bypasses this stage without consuming time; NORMAL plays it; STOP halts the sequence when reached.");
        mode.textFromValueFunction = modeText;

        addLabel ("NORMAL", { centreX - 40, 508, 80, 18 }, 16.0f);
        addLabel ("SKIP", { centreX - 61, 535, 48, 19 }, 16.0f);
        addLabel ("STOP", { centreX + 14, 535, 48, 19 }, 16.0f);

        addLabel ("SET", { centreX - 30, 635, 60, 20 }, 17.0f);
        auto& set = setButtons[stepIndex];
        set.setButtonText ({});
        set.setTooltip ("Select and audition stage " + juce::String (step + 1)
                        + ". During playback, restart immediately from this stage.");
        set.onClick = [this, step] { processor.requestStep (step); };
        addAndMakeVisible (set);
        set.setBounds (centreX - 17, 657, 34, 34);
    }

    for (int row = 0; row < numRows; ++row)
    {
        const auto rowIndex = static_cast<size_t> (row);
        const auto centreY = rowCentres[rowIndex];
        auto& range = rangeSliders[rowIndex];
        setupRotary (range, ids::rowRange (row), "range", rangeAttachments[rowIndex]);
        range.setRange (0.0, 2.0, 1.0);
        range.setBounds (rangeCentreX - 52, centreY - 52, 104, 104);
        range.setName ("Row " + juce::String (row + 1) + " range");
        range.setTooltip (row == 0 ? "X1: 2 octaves; X2: 4 octaves; X4: 8 octaves (clipped to the MIDI note range)."
                                    : "X1 scales the row to 0–32; X2 to 0–64; X4 to the full 0–127 MIDI range.");
        range.textFromValueFunction = [] (double value)
        {
            return "X" + juce::String (1 << juce::jlimit (0, 2, juce::roundToInt (value)));
        };

        addLabel ("ROW " + juce::String::charToString ((juce::juce_wchar) ('A' + row)),
                  { 1207, centreY - 70, 82, 20 }, 18.0f, juce::Justification::left);
        addLabel ("X2", { rangeCentreX - 24, centreY - 70, 48, 19 }, 17.0f);
        addLabel ("X1", { 1231, centreY - 10, 39, 19 }, 17.0f);
        addLabel ("X4", { 1380, centreY - 10, 39, 19 }, 17.0f);
        addLabel (row == 0 ? "NOTE OUTPUT" : row == 1 ? "CC 1 OUTPUT" : "CC 74 / TIME",
                  { 1263, centreY + 48, 122, 14 }, 14.0f);
    }

    // Clock and transport section.
    addLabel ("OSCILLATOR ON", { 32, 102, 158, 22 }, 18.0f);
    oscillatorButton.getProperties().set ("kind", "lamp");
    oscillatorButton.setTooltip ("Start or stop the sequencer. Press Set or Shift to restart after a Stop stage.");
    addAndMakeVisible (oscillatorButton);
    oscillatorButton.setBounds (98, 129, 26, 26);
    oscillatorAttachment = std::make_unique<ButtonAttachment> (
        processor.valueTreeState(), ids::clockEnabled, oscillatorButton);

    addLabel ("FREQUENCY RANGE", { 34, 160, 154, 21 }, 18.0f);
    setupRotary (clockRangeSlider, ids::clockRange, "clock", clockRangeAttachment);
    clockRangeSlider.setRange (0.0, 5.0, 1.0);
    clockRangeSlider.setBounds (55, 183, 112, 112);
    clockRangeSlider.setTooltip ("Six free-running tempo ranges. Disabled while host sync is active.");
    clockRangeSlider.textFromValueFunction = [] (double value)
    {
        return "RANGE " + juce::String (juce::roundToInt (value) + 1);
    };
    addLabel ("1", { 40, 239, 20, 20 }, 16.0f);
    addLabel ("6", { 164, 239, 20, 20 }, 16.0f);

    addLabel ("FREQUENCY VERNIER", { 31, 305, 160, 21 }, 18.0f);
    setupRotary (vernierSlider, ids::clockVernier, "clock", vernierAttachment);
    vernierSlider.setBounds (55, 326, 112, 112);
    vernierSlider.setTooltip ("Fine free-running clock frequency. The readout below shows the resulting BPM.");
    vernierSlider.textFromValueFunction = [this] (double value)
    {
        const auto state = processor.snapshot();
        return juce::String (SequencerEngine::freeBpm (state.clockRange, static_cast<float> (value)), 1) + " BPM";
    };

    oscillatorButton.setBounds (91, 459, 38, 38);
    addLabel ("OSC ON", { 36, 468, 50, 20 }, 16.0f, juce::Justification::right);
    addLabel ("OFF", { 135, 468, 37, 20 }, 16.0f, juce::Justification::left);

    addLabel ("HOST SYNC", { 41, 515, 140, 22 }, 18.0f);
    hostSyncButton.getProperties().set ("kind", "rocker");
    hostSyncButton.setTooltip ("On: follow host tempo and transport. Off: use the free-running frequency controls.");
    addAndMakeVisible (hostSyncButton);
    hostSyncButton.setBounds (63, 543, 96, 42);
    hostSyncAttachment = std::make_unique<ButtonAttachment> (
        processor.valueTreeState(), ids::hostSync, hostSyncButton);

    addLabel ("STEP DIVISION", { 37, 593, 148, 20 }, 17.0f);
    divisionBox.addItemList (Parameters::divisionNames(), 1);
    divisionBox.setTooltip ("Musical duration of a stage when host sync is active.");
    addAndMakeVisible (divisionBox);
    divisionBox.setBounds (46, 615, 130, 29);
    divisionAttachment = std::make_unique<ComboBoxAttachment> (
        processor.valueTreeState(), ids::division, divisionBox);

    clockReadout.setJustificationType (juce::Justification::centred);
    clockReadout.setFont (ui::Le960LookAndFeel::font (18.0f, ui::FontWeight::semibold));
    clockReadout.setColour (juce::Label::textColourId, juce::Colour (0xffe2b19d));
    clockReadout.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (clockReadout);
    clockReadout.setBounds (34, 652, 154, 25);

    // Third-row timing and manual advance.
    addLabel ("3RD ROW CONTROL", { 1211, 508, 226, 20 }, 18.0f);
    addLabel ("OF TIMING", { 1211, 528, 226, 18 }, 16.0f);
    addLabel ("OFF", { 1226, 574, 48, 20 }, 16.0f);
    addLabel ("ON", { 1375, 574, 40, 20 }, 16.0f);
    thirdTimingButton.getProperties().set ("kind", "rocker");
    thirdTimingButton.setTooltip ("Off: row C emits CC 74. On: row C varies each stage from 4x to 1/4x the base duration; anti-clockwise is slower.");
    addAndMakeVisible (thirdTimingButton);
    thirdTimingButton.setBounds (1280, 566, 88, 42);
    thirdTimingAttachment = std::make_unique<ButtonAttachment> (
        processor.valueTreeState(), ids::thirdRowTiming, thirdTimingButton);

    addLabel ("SHIFT", { rangeCentreX - 60, 624, 120, 22 }, 18.0f);
    shiftButton.setButtonText ({});
    shiftButton.setTooltip ("Advance to the next stage. When stopped, audition the selected stage.");
    shiftButton.onClick = [this] { processor.requestShift(); };
    addAndMakeVisible (shiftButton);
    shiftButton.setBounds (rangeCentreX - 18, 650, 36, 36);

    // Small embedded brand mark.
    addAndMakeVisible (brandMark);
    brandMark.setBounds (34, 725, 42, 38);
    addLabel ("oncTom audio", { 77, 733, 100, 24 }, 17.0f, juce::Justification::left,
              ui::FontWeight::medium, juce::Colour (0xff7fb8c5));

    // DAW/MIDI strip.
    addLabel ("MIDI CH", { 196, 735, 77, 24 }, 17.0f, juce::Justification::right);
    for (int channel = 1; channel <= 16; ++channel)
        channelBox.addItem (juce::String (channel), channel);
    channelBox.setTooltip ("MIDI channel for generated notes and controllers. Incoming MIDI passes through unchanged.");
    addAndMakeVisible (channelBox);
    channelBox.setBounds (281, 733, 62, 29);
    channelAttachment = std::make_unique<ComboBoxAttachment> (
        processor.valueTreeState(), ids::channel, channelBox);

    addLabel ("ROOT", { 356, 735, 54, 24 }, 17.0f, juce::Justification::right);
    rootBox.addItemList (Parameters::rootNames(), 1);
    rootBox.setTooltip ("Lowest note of row A. Numbers in parentheses are MIDI note numbers.");
    addAndMakeVisible (rootBox);
    rootBox.setBounds (417, 733, 101, 29);
    rootAttachment = std::make_unique<ComboBoxAttachment> (
        processor.valueTreeState(), ids::rootNote, rootBox);

    addLabel ("VELOCITY", { 531, 735, 75, 24 }, 17.0f, juce::Justification::right);
    velocitySlider.setSliderStyle (juce::Slider::LinearHorizontal);
    velocitySlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    velocitySlider.setRange (1.0, 127.0, 1.0);
    velocitySlider.setTooltip ("Velocity of generated MIDI notes.");
    addAndMakeVisible (velocitySlider);
    velocitySlider.setBounds (615, 735, 94, 25);
    velocityAttachment = std::make_unique<SliderAttachment> (
        processor.valueTreeState(), ids::velocity, velocitySlider);
    velocityReadout.setJustificationType (juce::Justification::centred);
    velocityReadout.setFont (ui::Le960LookAndFeel::font (18.0f));
    velocityReadout.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (velocityReadout);
    velocityReadout.setBounds (711, 734, 38, 25);

    addLabel ("GATE", { 756, 735, 50, 24 }, 17.0f, juce::Justification::right);
    gateSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    gateSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    gateSlider.setRange (0.05, 1.0, 0.001);
    gateSlider.setTooltip ("Note length as a proportion of the current stage duration.");
    addAndMakeVisible (gateSlider);
    gateSlider.setBounds (813, 735, 94, 25);
    gateAttachment = std::make_unique<SliderAttachment> (
        processor.valueTreeState(), ids::gate, gateSlider);
    gateReadout.setJustificationType (juce::Justification::centred);
    gateReadout.setFont (ui::Le960LookAndFeel::font (18.0f));
    gateReadout.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (gateReadout);
    gateReadout.setBounds (909, 734, 54, 25);

    statusReadout.setJustificationType (juce::Justification::right);
    statusReadout.setFont (ui::Le960LookAndFeel::font (18.0f, ui::FontWeight::medium));
    statusReadout.setColour (juce::Label::textColourId, juce::Colour (0xffb7bcb4));
    statusReadout.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (statusReadout);
    statusReadout.setBounds (1020, 733, 420, 26);

    startTimerHz (30);
    timerCallback();
}

Le960Panel::~Le960Panel()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

juce::Label* Le960Panel::addLabel (const juce::String& text, juce::Rectangle<int> bounds,
                                    float size, juce::Justification justification,
                                    ui::FontWeight weight, juce::Colour colour)
{
    auto label = std::make_unique<juce::Label>();
    label->setText (text, juce::dontSendNotification);
    label->setBounds (bounds);
    label->setFont (ui::Le960LookAndFeel::font (size, weight));
    label->setJustificationType (justification);
    label->setColour (juce::Label::textColourId, colour);
    label->setInterceptsMouseClicks (false, false);
    addAndMakeVisible (*label);
    staticLabels.push_back (std::move (label));
    return staticLabels.back().get();
}

void Le960Panel::setupRotary (juce::Slider& slider, const juce::String& parameterID,
                              const juce::String& kind,
                              std::unique_ptr<SliderAttachment>& attachment)
{
    slider.getProperties().set ("kind", kind);
    slider.setSliderStyle (juce::Slider::Rotary);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    const auto threePosition = kind == "mode" || kind == "range";
    const auto start = juce::MathConstants<float>::pi * (threePosition ? 1.5f : 1.25f);
    const auto end = juce::MathConstants<float>::pi * (threePosition ? 2.5f : 2.75f);
    slider.setRotaryParameters (start, end, true);
    slider.setSliderSnapsToMousePosition (false);
    slider.setMouseDragSensitivity (190);
    slider.setPopupDisplayEnabled (true, true, this);
    addAndMakeVisible (slider);
    attachment = std::make_unique<SliderAttachment> (processor.valueTreeState(), parameterID, slider);
}

void Le960Panel::timerCallback()
{
    const auto state = processor.snapshot();
    stageLamps.setState (processor.currentStep(), processor.sequencerRunning());

    for (int row = 0; row < numRows; ++row)
        for (int step = 0; step < numSteps; ++step)
        {
            const auto rowIndex = static_cast<size_t> (row);
            const auto stepIndex = static_cast<size_t> (step);
            valueLabels[rowIndex][stepIndex].setText (
                SequencerEngine::valueText (state, row, step, state.values[rowIndex][stepIndex]),
                juce::dontSendNotification);
        }

    const auto hostClock = state.hostSync && processor.hostClockActive();
    clockRangeSlider.setEnabled (! hostClock);
    vernierSlider.setEnabled (! hostClock);
    divisionBox.setEnabled (hostClock);
    clockReadout.setText (hostClock
        ? "HOST  " + Parameters::divisionNames()[state.division]
        : "FREE  " + juce::String (SequencerEngine::freeBpm (state.clockRange, state.clockVernier), 1) + " BPM",
        juce::dontSendNotification);

    velocityReadout.setText (juce::String (state.velocity), juce::dontSendNotification);
    gateReadout.setText (juce::String (juce::roundToInt (state.gate * 100.0f)) + "%",
                         juce::dontSendNotification);
    statusReadout.setText (juce::String (processor.sequencerRunning() ? "RUNNING" : "HOLD")
                           + "  /  STAGE " + juce::String (processor.currentStep() + 1)
                           + "  /  MIDI OUT " + juce::String (state.channel),
                           juce::dontSendNotification);
}

Le960AudioProcessorEditor::Le960AudioProcessorEditor (Le960AudioProcessor& p)
    : juce::AudioProcessorEditor (p), panel (p), resizer (this, &constrainer)
{
    setOpaque (true);
    setResizable (true, false);
    constrainer.setFixedAspectRatio (static_cast<double> (Le960Panel::designWidth)
                                     / Le960Panel::designHeight);
    constrainer.setSizeLimits (1050, 553, 2400, 1264);
    setResizeLimits (1050, 553, 2400, 1264);

    panel.setSize (Le960Panel::designWidth, Le960Panel::designHeight);
    addAndMakeVisible (panel);
    addAndMakeVisible (resizer);
    setSize (Le960Panel::designWidth, Le960Panel::designHeight);
}

void Le960AudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff090b0c));
}

void Le960AudioProcessorEditor::resized()
{
    const auto scale = juce::jmin (static_cast<float> (getWidth()) / Le960Panel::designWidth,
                                   static_cast<float> (getHeight()) / Le960Panel::designHeight);
    const auto offsetX = (getWidth() - Le960Panel::designWidth * scale) * 0.5f;
    const auto offsetY = (getHeight() - Le960Panel::designHeight * scale) * 0.5f;
    panel.setBounds (0, 0, Le960Panel::designWidth, Le960Panel::designHeight);
    panel.setTransform (juce::AffineTransform::scale (scale).translated (offsetX, offsetY));
    resizer.setBounds (getWidth() - 22, getHeight() - 22, 20, 20);
}
} // namespace le960
