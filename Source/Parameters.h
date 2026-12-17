#pragma once

#include "SequencerEngine.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace le960
{
namespace ids
{
inline const juce::String clockEnabled { "clock.enabled" };
inline const juce::String hostSync { "clock.hostSync" };
inline const juce::String clockRange { "clock.range" };
inline const juce::String clockVernier { "clock.vernier" };
inline const juce::String division { "clock.division" };
inline const juce::String thirdRowTiming { "timing.thirdRow" };
inline const juce::String channel { "midi.channel" };
inline const juce::String rootNote { "midi.rootNote" };
inline const juce::String velocity { "midi.velocity" };
inline const juce::String gate { "midi.gate" };

juce::String stepValue (int row, int step);
juce::String stepMode (int step);
juce::String rowRange (int row);
} // namespace ids

class Parameters
{
public:
    explicit Parameters (juce::AudioProcessor& processor);

    juce::AudioProcessorValueTreeState apvts;
    SequencerSnapshot snapshot() const noexcept;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static const juce::StringArray& divisionNames();
    static const juce::StringArray& rootNames();
    static int rootMidiNote (int choiceIndex) noexcept;

private:
    std::array<std::array<std::atomic<float>*, numSteps>, numRows> values {};
    std::array<std::atomic<float>*, numSteps> modes {};
    std::array<std::atomic<float>*, numRows> ranges {};

    std::atomic<float>* clockEnabled = nullptr;
    std::atomic<float>* hostSync = nullptr;
    std::atomic<float>* clockRange = nullptr;
    std::atomic<float>* clockVernier = nullptr;
    std::atomic<float>* division = nullptr;
    std::atomic<float>* thirdRowTiming = nullptr;
    std::atomic<float>* channel = nullptr;
    std::atomic<float>* rootNote = nullptr;
    std::atomic<float>* velocity = nullptr;
    std::atomic<float>* gate = nullptr;
};
} // namespace le960
