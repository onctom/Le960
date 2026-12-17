#include "Parameters.h"

#include <algorithm>

namespace le960
{
namespace ids
{
juce::String stepValue (int row, int step)
{
    return "step.value." + juce::String (row) + "." + juce::String (step);
}

juce::String stepMode (int step)
{
    return "step.mode." + juce::String (step);
}

juce::String rowRange (int row)
{
    return "row.range." + juce::String (row);
}
} // namespace ids

namespace
{
template <typename ParameterType, typename... Args>
std::unique_ptr<ParameterType> parameter (const juce::String& id, const juce::String& name,
                                          Args&&... args)
{
    return std::make_unique<ParameterType> (juce::ParameterID { id, 1 }, name,
                                             std::forward<Args> (args)...);
}

float load (const std::atomic<float>* value) noexcept
{
    return value != nullptr ? value->load (std::memory_order_relaxed) : 0.0f;
}
} // namespace

Parameters::Parameters (juce::AudioProcessor& processor)
    : apvts (processor, nullptr, "Parameters", createLayout())
{
    for (int row = 0; row < numRows; ++row)
    {
        const auto rowIndex = static_cast<size_t> (row);
        ranges[rowIndex] = apvts.getRawParameterValue (ids::rowRange (row));
        for (int step = 0; step < numSteps; ++step)
            values[rowIndex][static_cast<size_t> (step)] =
                apvts.getRawParameterValue (ids::stepValue (row, step));
    }

    for (int step = 0; step < numSteps; ++step)
        modes[static_cast<size_t> (step)] = apvts.getRawParameterValue (ids::stepMode (step));

    clockEnabled = apvts.getRawParameterValue (ids::clockEnabled);
    hostSync = apvts.getRawParameterValue (ids::hostSync);
    clockRange = apvts.getRawParameterValue (ids::clockRange);
    clockVernier = apvts.getRawParameterValue (ids::clockVernier);
    division = apvts.getRawParameterValue (ids::division);
    thirdRowTiming = apvts.getRawParameterValue (ids::thirdRowTiming);
    channel = apvts.getRawParameterValue (ids::channel);
    rootNote = apvts.getRawParameterValue (ids::rootNote);
    velocity = apvts.getRawParameterValue (ids::velocity);
    gate = apvts.getRawParameterValue (ids::gate);
}

SequencerSnapshot Parameters::snapshot() const noexcept
{
    SequencerSnapshot result;

    for (int row = 0; row < numRows; ++row)
    {
        const auto rowIndex = static_cast<size_t> (row);
        result.ranges[rowIndex] = juce::roundToInt (load (ranges[rowIndex]));
        for (int step = 0; step < numSteps; ++step)
        {
            const auto stepIndex = static_cast<size_t> (step);
            result.values[rowIndex][stepIndex] = load (values[rowIndex][stepIndex]);
        }
    }

    for (int step = 0; step < numSteps; ++step)
        result.modes[static_cast<size_t> (step)] =
            juce::roundToInt (load (modes[static_cast<size_t> (step)]));

    result.clockEnabled = load (clockEnabled) >= 0.5f;
    result.hostSync = load (hostSync) >= 0.5f;
    result.clockRange = juce::roundToInt (load (clockRange));
    result.clockVernier = load (clockVernier);
    result.division = juce::roundToInt (load (division));
    result.thirdRowTiming = load (thirdRowTiming) >= 0.5f;
    result.channel = juce::roundToInt (load (channel)) + 1;
    result.rootNote = rootMidiNote (juce::roundToInt (load (rootNote)));
    result.velocity = juce::roundToInt (load (velocity));
    result.gate = load (gate);
    return result;
}

const juce::StringArray& Parameters::divisionNames()
{
    static const juce::StringArray names { "1/4", "1/8", "1/8 T", "1/16",
                                            "1/16 T", "1/32", "1/32 T" };
    return names;
}

const juce::StringArray& Parameters::rootNames()
{
    static const juce::StringArray names { "C0 (24)", "C1 (36)", "C2 (48)", "C3 (60)" };
    return names;
}

int Parameters::rootMidiNote (int choiceIndex) noexcept
{
    constexpr std::array<int, 4> notes { 24, 36, 48, 60 };
    return notes[static_cast<size_t> (std::clamp (choiceIndex, 0, 3))];
}

juce::AudioProcessorValueTreeState::ParameterLayout Parameters::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> result;

    result.push_back (parameter<juce::AudioParameterBool> (ids::clockEnabled, "Oscillator On", true));
    result.push_back (parameter<juce::AudioParameterBool> (ids::hostSync, "Host Sync", true));
    result.push_back (parameter<juce::AudioParameterChoice> (
        ids::clockRange, "Frequency Range", juce::StringArray { "1", "2", "3", "4", "5", "6" }, 1));
    result.push_back (parameter<juce::AudioParameterFloat> (
        ids::clockVernier, "Frequency Vernier", juce::NormalisableRange<float> (0.0f, 1.0f), 0.65f));
    result.push_back (parameter<juce::AudioParameterChoice> (
        ids::division, "Host Step Division", divisionNames(), 3));
    result.push_back (parameter<juce::AudioParameterBool> (ids::thirdRowTiming, "Third Row Timing", false));

    juce::StringArray channels;
    for (int channelNumber = 1; channelNumber <= 16; ++channelNumber)
        channels.add (juce::String (channelNumber));

    result.push_back (parameter<juce::AudioParameterChoice> (ids::channel, "MIDI Channel", channels, 0));
    result.push_back (parameter<juce::AudioParameterChoice> (ids::rootNote, "Root Note", rootNames(), 1));
    result.push_back (parameter<juce::AudioParameterInt> (
        ids::velocity, "Velocity", 1, 127, 100));
    result.push_back (parameter<juce::AudioParameterFloat> (
        ids::gate, "Gate Length", juce::NormalisableRange<float> (0.05f, 1.0f), 0.80f));

    constexpr std::array<const char*, numRows> rowNames { "A Note", "B Control", "C Control" };
    constexpr std::array<int, numRows> defaultRanges { 0, 2, 2 };

    for (int row = 0; row < numRows; ++row)
    {
        const auto rowIndex = static_cast<size_t> (row);
        result.push_back (parameter<juce::AudioParameterChoice> (
            ids::rowRange (row), juce::String (rowNames[rowIndex]) + " Range",
            juce::StringArray { "X1", "X2", "X4" }, defaultRanges[rowIndex]));

        for (int step = 0; step < numSteps; ++step)
        {
            auto defaultValue = 0.5f;
            if (row == 0)
            {
                constexpr std::array<float, numSteps> notes { 0.0f, 3.0f, 5.0f, 7.0f,
                                                               10.0f, 7.0f, 5.0f, 3.0f };
                defaultValue = notes[static_cast<size_t> (step)] / 24.0f;
            }
            else if (row == 1)
            {
                defaultValue = 0.45f + 0.35f * static_cast<float> ((step % 4) / 3.0f);
            }

            result.push_back (parameter<juce::AudioParameterFloat> (
                ids::stepValue (row, step),
                "Step " + juce::String (step + 1) + " " + rowNames[rowIndex],
                juce::NormalisableRange<float> (0.0f, 1.0f), defaultValue));
        }
    }

    for (int step = 0; step < numSteps; ++step)
        result.push_back (parameter<juce::AudioParameterChoice> (
            ids::stepMode (step), "Step " + juce::String (step + 1) + " Mode",
            juce::StringArray { "Skip", "Normal", "Stop" }, normal));

    return { result.begin(), result.end() };
}
} // namespace le960
