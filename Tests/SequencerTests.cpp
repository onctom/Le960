#include "SequencerEngine.h"

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

using namespace le960;

namespace
{
struct Event
{
    std::int64_t frame;
    juce::MidiMessage message;
};

struct Harness
{
    SequencerEngine engine;
    SequencerSnapshot state;
    std::vector<Event> events;
    std::int64_t frames = 0;

    Harness()
    {
        engine.prepare (48000.0);
        state.modes.fill (normal);
        for (auto& row : state.values)
            row.fill (0.5f);
        state.hostSync = false;
        state.clockRange = 5;
        state.clockVernier = 1.0f; // 480 BPM: one base stage is 6000 samples.
    }

    void run (int blockCount, int blockSize = 480, HostTiming timing = {})
    {
        for (int block = 0; block < blockCount; ++block)
        {
            juce::MidiBuffer midi;
            engine.process (blockSize, timing, state, midi);

            for (const auto item : midi)
                events.push_back ({ frames + item.samplePosition, item.getMessage() });

            frames += blockSize;
            if (timing.available && timing.playing)
                timing.ppqPosition += static_cast<double> (blockSize) / 48000.0 * timing.bpm / 60.0;
        }
    }

    std::vector<Event> notesOn() const
    {
        std::vector<Event> result;
        for (const auto& event : events)
            if (event.message.isNoteOn())
                result.push_back (event);
        return result;
    }
};

int failures = 0;

void expect (bool condition, const std::string& message)
{
    if (! condition)
    {
        ++failures;
        std::cerr << "FAIL: " << message << '\n';
    }
}

void testFreeClockAndGate()
{
    Harness test;
    test.run (30);
    const auto notes = test.notesOn();
    expect (notes.size() >= 3, "free clock emits repeated notes");
    if (notes.size() >= 2)
    {
        expect (notes[0].frame == 0, "first free-clock note starts at frame zero");
        expect (notes[1].frame == 6000, "480 BPM produces a 6000-frame base stage");
    }

    auto foundGateOff = false;
    for (const auto& event : test.events)
        if (event.message.isNoteOff() && event.frame == 4800)
            foundGateOff = true;
    expect (foundGateOff, "80 percent gate closes the first note at frame 4800");
}

void testSkipConsumesNoTime()
{
    Harness test;
    test.state.modes[1] = skip;
    test.state.values[0][1] = 0.0f;
    test.state.values[0][2] = 1.0f;
    test.run (30);
    const auto notes = test.notesOn();
    expect (notes.size() >= 2, "skip sequence still emits notes");
    if (notes.size() >= 2)
    {
        expect (notes[1].frame == 6000, "skipped stage adds no extra delay");
        expect (notes[1].message.getNoteNumber() == SequencerEngine::noteForValue (1.0f, 0, 36),
                "the stage after Skip supplies the second note");
    }
}

void testStopAndShiftRestart()
{
    Harness test;
    test.state.modes[1] = stop;
    test.run (40);
    expect (test.notesOn().size() == 1, "Stop prevents subsequent stage notes");
    expect (! test.engine.isRunning(), "Stop stage halts the engine");
    expect (test.engine.getCurrentStep() == 1, "Stop stage remains selected");

    const auto oldNoteCount = test.notesOn().size();
    test.engine.requestShift();
    test.run (1);
    expect (test.notesOn().size() == oldNoteCount + 1, "Shift restarts after Stop");
    expect (test.engine.isRunning(), "Shift clears the stopped state");
}

void testThirdRowTiming()
{
    Harness slow;
    slow.state.thirdRowTiming = true;
    slow.state.values[2][0] = 0.0f;
    slow.run (80);
    const auto slowNotes = slow.notesOn();
    expect (slowNotes.size() >= 2 && slowNotes[1].frame == 24000,
            "fully anti-clockwise timing row makes stage one four times longer");

    Harness fast;
    fast.state.thirdRowTiming = true;
    fast.state.values[2][0] = 1.0f;
    fast.run (20);
    const auto fastNotes = fast.notesOn();
    expect (fastNotes.size() >= 2 && fastNotes[1].frame == 1500,
            "fully clockwise timing row makes stage one four times shorter");
}

void testHostClock()
{
    Harness test;
    test.state.hostSync = true;
    test.state.division = 3;
    HostTiming timing;
    timing.available = true;
    timing.playing = true;
    timing.bpm = 120.0;
    test.run (30, 480, timing);
    const auto notes = test.notesOn();
    expect (notes.size() >= 2, "host clock emits notes");
    if (notes.size() >= 2)
        expect (notes[1].frame == 6000, "host 1/16 at 120 BPM is sample accurate");
}

void testManualAuditionAndControllers()
{
    Harness test;
    test.state.hostSync = true;
    test.state.channel = 7;
    test.state.ranges[1] = 2;
    test.state.values[1][3] = 1.0f;
    test.engine.requestSet (3);
    HostTiming timing;
    timing.available = true;
    timing.playing = false;
    timing.bpm = 120.0;
    test.run (1, 480, timing);

    auto audition = false;
    auto controller = false;
    for (const auto& event : test.events)
    {
        audition = audition || (event.message.isNoteOn() && event.message.getChannel() == 7);
        controller = controller || (event.message.isController() && event.message.getControllerNumber() == 1
                                    && event.message.getControllerValue() == 127
                                    && event.message.getChannel() == 7);
    }
    expect (audition, "Set auditions a stage while host transport is stopped");
    expect (controller, "stage controller output uses the selected channel and full X4 range");
}

void testAllSkipStopsCleanly()
{
    Harness test;
    test.state.modes.fill (skip);
    test.run (5);
    expect (test.notesOn().empty(), "an all-Skip pattern emits no notes");
    expect (! test.engine.isRunning(), "an all-Skip pattern does not spin forever");
}
} // namespace

int main()
{
    testFreeClockAndGate();
    testSkipConsumesNoTime();
    testStopAndShiftRestart();
    testThirdRowTiming();
    testHostClock();
    testManualAuditionAndControllers();
    testAllSkipStopsCleanly();

    if (failures == 0)
    {
        std::cout << "All Le960 sequencer tests passed.\n";
        return EXIT_SUCCESS;
    }

    std::cerr << failures << " sequencer test(s) failed.\n";
    return EXIT_FAILURE;
}
