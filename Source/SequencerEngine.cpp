#include "SequencerEngine.h"

#include <juce_core/juce_core.h>

#include <algorithm>
#include <cmath>
#include <limits>

namespace le960
{
namespace
{
constexpr std::array<double, 7> divisions { 1.0, 0.5, 1.0 / 3.0, 0.25,
                                             1.0 / 6.0, 0.125, 1.0 / 12.0 };
constexpr std::array<double, 6> rangeLow { 20.0, 40.0, 60.0, 80.0, 120.0, 160.0 };
constexpr std::array<double, 6> rangeHigh { 60.0, 120.0, 180.0, 240.0, 360.0, 480.0 };

int clampedIndex (int value, int count)
{
    return std::clamp (value, 0, count - 1);
}
} // namespace

SequencerEngine::SequencerEngine()
{
    state.modes.fill (normal);
    for (auto& row : state.values)
        row.fill (0.5f);
}

void SequencerEngine::prepare (double newSampleRate)
{
    sampleRate = newSampleRate > 1000.0 ? newSampleRate : 48000.0;
    reset();
}

void SequencerEngine::reset()
{
    framePosition = 0;
    nextFreeEventFrame = 0;
    nextHostEventPpq = 0.0;
    expectedHostPpq = 0.0;
    lastDurationSeconds = 0.125;
    stage = 0;
    manualRequest = -1;
    shiftRequested = false;
    stopLatched = false;
    hostWasPlaying = false;
    hostModeWasActive = false;
    freeWasRunning = false;
    clockWasEnabled = false;
    haveHostPosition = false;
    activeNote = {};
    pendingSet.store (-1);
    pendingShift.store (false);
    currentStep.store (0);
    running.store (false);
    hostClockActive.store (false);
}

void SequencerEngine::requestSet (int step)
{
    pendingSet.store (std::clamp (step, 0, numSteps - 1));
}

void SequencerEngine::requestShift()
{
    pendingShift.store (true);
}

int SequencerEngine::noteForValue (float value, int range, int root) noexcept
{
    constexpr std::array<int, 3> semitones { 24, 48, 96 };
    const auto span = semitones[static_cast<size_t> (clampedIndex (range, 3))];
    return std::clamp (root + juce::roundToInt (std::clamp (value, 0.0f, 1.0f) * span),
                       0, 127);
}

int SequencerEngine::ccForValue (float value, int range) noexcept
{
    constexpr std::array<int, 3> maxima { 32, 64, 127 };
    const auto maximum = maxima[static_cast<size_t> (clampedIndex (range, 3))];
    return std::clamp (juce::roundToInt (std::clamp (value, 0.0f, 1.0f) * maximum),
                       0, 127);
}

float SequencerEngine::timingMultiplier (float value) noexcept
{
    // Anti-clockwise is four times slower; clockwise is four times faster.
    return std::pow (4.0f, 1.0f - 2.0f * std::clamp (value, 0.0f, 1.0f));
}

double SequencerEngine::divisionPpq (int division) noexcept
{
    return divisions[static_cast<size_t> (clampedIndex (division, static_cast<int> (divisions.size())))];
}

double SequencerEngine::freeBpm (int range, float vernier) noexcept
{
    const auto index = clampedIndex (range, static_cast<int> (rangeLow.size()));
    const auto arrayIndex = static_cast<size_t> (index);
    return rangeLow[arrayIndex]
         * std::pow (rangeHigh[arrayIndex] / rangeLow[arrayIndex], std::clamp (vernier, 0.0f, 1.0f));
}

juce::String SequencerEngine::valueText (const SequencerSnapshot& snapshot, int row,
                                         int step, float value)
{
    juce::ignoreUnused (step);

    if (row == 0)
        return juce::MidiMessage::getMidiNoteName (
            noteForValue (value, snapshot.ranges[0], snapshot.rootNote), true, true, 3);

    if (row == 2 && snapshot.thirdRowTiming)
        return juce::String (timingMultiplier (value), 2) + "x";

    const auto controller = row == 1 ? 1 : 74;
    return "CC" + juce::String (controller) + " "
         + juce::String (ccForValue (value, snapshot.ranges[static_cast<size_t> (row)]));
}

void SequencerEngine::process (int numSamples, const HostTiming& timing,
                               const SequencerSnapshot& snapshot, juce::MidiBuffer& midi)
{
    if (numSamples <= 0)
        return;

    state = snapshot;
    state.channel = std::clamp (state.channel, 1, 16);
    state.velocity = std::clamp (state.velocity, 1, 127);
    state.gate = std::clamp (state.gate, 0.02f, 1.0f);

    const auto blockStart = framePosition;
    const auto blockEnd = blockStart + numSamples;
    const auto hostMode = state.hostSync && timing.available && timing.bpm > 1.0;
    hostClockActive.store (hostMode, std::memory_order_relaxed);
    const auto justEnabled = state.clockEnabled && ! clockWasEnabled;

    manualRequest = pendingSet.exchange (-1);
    shiftRequested = pendingShift.exchange (false);

    if (! state.clockEnabled)
    {
        if (clockWasEnabled)
            stopActiveNote (0, midi);

        stopLatched = false;
        freeWasRunning = false;
        haveHostPosition = false;
        setRunning (false);
    }
    else if (justEnabled)
    {
        stopLatched = false;
        stage = 0;
        currentStep.store (0);
        nextFreeEventFrame = blockStart;
        nextHostEventPpq = timing.ppqPosition;
        haveHostPosition = false;
    }

    if (hostMode)
    {
        freeWasRunning = false;
        const auto blockPpq = static_cast<double> (numSamples) / sampleRate
                            * timing.bpm / 60.0;

        if (timing.playing && state.clockEnabled)
        {
            const auto jumped = haveHostPosition
                             && std::abs (timing.ppqPosition - expectedHostPpq) > 0.25;
            const auto newTransport = ! hostWasPlaying || ! hostModeWasActive || justEnabled || jumped;

            if (newTransport)
            {
                stopActiveNote (0, midi);
                stopLatched = false;
                stage = 0;
                currentStep.store (0);
                nextHostEventPpq = timing.ppqPosition;
                setRunning (true);
            }

            processManualRequests (true, timing.ppqPosition, midi);

            if (! stopLatched)
                processHostBlock (numSamples, timing, midi);

            expectedHostPpq = timing.ppqPosition + blockPpq;
            haveHostPosition = true;
        }
        else
        {
            if (hostWasPlaying)
                stopActiveNote (0, midi);

            haveHostPosition = false;
            setRunning (false);
            processManualRequests (false, timing.ppqPosition, midi);
        }

        hostWasPlaying = timing.playing;
        hostModeWasActive = true;
    }
    else
    {
        hostWasPlaying = false;
        hostModeWasActive = false;
        haveHostPosition = false;

        const auto canRun = state.clockEnabled && ! stopLatched;
        if (canRun && (! freeWasRunning || justEnabled))
        {
            stage = justEnabled ? 0 : stage;
            nextFreeEventFrame = blockStart;
            setRunning (true);
        }

        processManualRequests (state.clockEnabled, 0.0, midi);

        if (state.clockEnabled && ! stopLatched)
            processFreeBlock (numSamples, freeBpm (state.clockRange, state.clockVernier), midi);
        else
            setRunning (false);

        freeWasRunning = state.clockEnabled && ! stopLatched;
    }

    emitDueNoteOff (blockEnd, blockStart, numSamples, midi);
    framePosition = blockEnd;
    clockWasEnabled = state.clockEnabled;
}

void SequencerEngine::processManualRequests (bool canRun, double blockPpq,
                                             juce::MidiBuffer& midi)
{
    auto request = manualRequest;

    if (shiftRequested)
        request = nextStage (request >= 0 ? request : currentStep.load());

    if (request < 0)
        return;

    stopActiveNote (0, midi);
    stopLatched = false;
    stage = request;
    currentStep.store (request);

    if (canRun && state.clockEnabled)
    {
        nextHostEventPpq = blockPpq;
        nextFreeEventFrame = framePosition;
        setRunning (true);
    }
    else
    {
        setRunning (false);
        emitAudition (request, 0, midi);
    }
}

void SequencerEngine::processHostBlock (int numSamples, const HostTiming& timing,
                                        juce::MidiBuffer& midi)
{
    const auto blockPpq = static_cast<double> (numSamples) / sampleRate * timing.bpm / 60.0;
    const auto endPpq = timing.ppqPosition + blockPpq;
    const auto blockStart = framePosition;
    const auto basePpq = divisionPpq (state.division);

    if (nextHostEventPpq < timing.ppqPosition)
        nextHostEventPpq = timing.ppqPosition;

    for (int eventCount = 0;
         eventCount < 64 && nextHostEventPpq < endPpq && ! stopLatched && state.clockEnabled;
         ++eventCount)
    {
        const auto offset = std::clamp (
            static_cast<int> ((nextHostEventPpq - timing.ppqPosition) / blockPpq * numSamples),
            0, numSamples - 1);
        const auto eventFrame = blockStart + offset;

        emitDueNoteOff (eventFrame + 1, blockStart, numSamples, midi);
        const auto duration = emitCurrentStage (offset, eventFrame, basePpq, timing.bpm, midi);

        if (duration < 0.0)
            break;

        nextHostEventPpq += duration;
    }
}

void SequencerEngine::processFreeBlock (int numSamples, double bpm, juce::MidiBuffer& midi)
{
    const auto blockStart = framePosition;
    const auto blockEnd = blockStart + numSamples;

    if (nextFreeEventFrame < blockStart)
        nextFreeEventFrame = blockStart;

    for (int eventCount = 0;
         eventCount < 64 && nextFreeEventFrame < blockEnd && ! stopLatched && state.clockEnabled;
         ++eventCount)
    {
        const auto offset = static_cast<int> (nextFreeEventFrame - blockStart);
        emitDueNoteOff (nextFreeEventFrame + 1, blockStart, numSamples, midi);

        const auto duration = emitCurrentStage (offset, nextFreeEventFrame, 1.0, bpm, midi);
        if (duration < 0.0)
            break;

        const auto durationSamples = juce::jmax (1, juce::roundToInt (
            duration * 60.0 / bpm * sampleRate));
        nextFreeEventFrame += durationSamples;
    }
}

double SequencerEngine::emitCurrentStage (int offset, std::int64_t eventFrame, double basePpq,
                                          double bpm, juce::MidiBuffer& midi)
{
    juce::ignoreUnused (eventFrame);

    for (int inspected = 0; inspected < numSteps; ++inspected)
    {
        const auto mode = clampedIndex (state.modes[static_cast<size_t> (stage)], 3);

        if (mode == skip)
        {
            stage = nextStage (stage);
            continue;
        }

        currentStep.store (stage);

        if (mode == stop)
        {
            stopLatched = true;
            setRunning (false);
            stopActiveNote (offset, midi);
            return -1.0;
        }

        const auto durationPpq = basePpq * (state.thirdRowTiming
            ? static_cast<double> (timingMultiplier (state.values[2][static_cast<size_t> (stage)])) : 1.0);
        const auto durationSeconds = durationPpq * 60.0 / juce::jmax (1.0, bpm);
        lastDurationSeconds = durationSeconds;
        emitStageData (stage, offset, durationSeconds, midi);
        stage = nextStage (stage);
        return durationPpq;
    }

    stopLatched = true;
    setRunning (false);
    stopActiveNote (offset, midi);
    return -1.0;
}

void SequencerEngine::emitAudition (int stepToPlay, int offset, juce::MidiBuffer& midi)
{
    emitStageData (stepToPlay, offset, 0.18, midi);
}

void SequencerEngine::emitStageData (int stepToPlay, int offset, double durationSeconds,
                                     juce::MidiBuffer& midi)
{
    stopActiveNote (offset, midi);

    const auto stepIndex = clampedIndex (stepToPlay, numSteps);
    const auto arrayIndex = static_cast<size_t> (stepIndex);
    const auto note = noteForValue (state.values[0][arrayIndex], state.ranges[0], state.rootNote);
    const auto channel = state.channel;

    midi.addEvent (juce::MidiMessage::controllerEvent (
        channel, 1, ccForValue (state.values[1][arrayIndex], state.ranges[1])), offset);

    if (! state.thirdRowTiming)
        midi.addEvent (juce::MidiMessage::controllerEvent (
            channel, 74, ccForValue (state.values[2][arrayIndex], state.ranges[2])), offset);

    midi.addEvent (juce::MidiMessage::noteOn (channel, note,
                                               static_cast<juce::uint8> (state.velocity)), offset);

    activeNote.note = note;
    activeNote.channel = channel;
    activeNote.offFrame = framePosition + offset + juce::jmax (1, juce::roundToInt (
        durationSeconds * static_cast<double> (state.gate) * sampleRate));
}

void SequencerEngine::emitDueNoteOff (std::int64_t endFrameExclusive, std::int64_t blockStart,
                                      int numSamples, juce::MidiBuffer& midi)
{
    if (activeNote.note < 0 || activeNote.offFrame >= endFrameExclusive)
        return;

    const auto offset = std::clamp (static_cast<int> (activeNote.offFrame - blockStart),
                                    0, numSamples - 1);
    stopActiveNote (offset, midi);
}

void SequencerEngine::stopActiveNote (int offset, juce::MidiBuffer& midi)
{
    if (activeNote.note < 0)
        return;

    midi.addEvent (juce::MidiMessage::noteOff (activeNote.channel, activeNote.note), offset);
    activeNote = {};
}
} // namespace le960
