#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <atomic>
#include <cstdint>

namespace le960
{
constexpr int numSteps = 8;
constexpr int numRows = 3;

enum StepMode { skip = 0, normal = 1, stop = 2 };

struct SequencerSnapshot
{
    std::array<std::array<float, numSteps>, numRows> values {};
    std::array<int, numSteps> modes { normal, normal, normal, normal, normal, normal, normal, normal };
    std::array<int, numRows> ranges { 0, 2, 2 };

    bool clockEnabled = true;
    bool hostSync = true;
    bool thirdRowTiming = false;
    int clockRange = 1;
    float clockVernier = 0.65f;
    int division = 3;
    int channel = 1;
    int rootNote = 36;
    int velocity = 100;
    float gate = 0.80f;
};

struct HostTiming
{
    bool available = false;
    bool playing = false;
    double bpm = 120.0;
    double ppqPosition = 0.0;
};

class SequencerEngine
{
public:
    SequencerEngine();

    void prepare (double newSampleRate);
    void reset();

    void requestSet (int step);
    void requestShift();

    void process (int numSamples, const HostTiming& timing,
                  const SequencerSnapshot& snapshot, juce::MidiBuffer& midi);

    int getCurrentStep() const noexcept { return currentStep.load(); }
    bool isRunning() const noexcept { return running.load(); }
    bool isHostClockActive() const noexcept { return hostClockActive.load(); }

    static int noteForValue (float value, int range, int rootNote) noexcept;
    static int ccForValue (float value, int range) noexcept;
    static float timingMultiplier (float value) noexcept;
    static double divisionPpq (int division) noexcept;
    static double freeBpm (int range, float vernier) noexcept;
    static juce::String valueText (const SequencerSnapshot& snapshot, int row,
                                   int step, float value);

private:
    struct ActiveNote
    {
        int note = -1;
        int channel = 1;
        std::int64_t offFrame = 0;
    };

    double sampleRate = 48000.0;
    std::int64_t framePosition = 0;
    std::int64_t nextFreeEventFrame = 0;
    double nextHostEventPpq = 0.0;
    double expectedHostPpq = 0.0;
    double lastDurationSeconds = 0.125;

    int stage = 0;
    int manualRequest = -1;
    bool shiftRequested = false;
    bool stopLatched = false;
    bool hostWasPlaying = false;
    bool hostModeWasActive = false;
    bool freeWasRunning = false;
    bool clockWasEnabled = false;
    bool haveHostPosition = false;

    SequencerSnapshot state;
    ActiveNote activeNote;
    std::atomic<int> currentStep { 0 };
    std::atomic<bool> running { false };
    std::atomic<bool> hostClockActive { false };
    std::atomic<int> pendingSet { -1 };
    std::atomic<bool> pendingShift { false };

    void processHostBlock (int numSamples, const HostTiming& timing, juce::MidiBuffer& midi);
    void processFreeBlock (int numSamples, double bpm, juce::MidiBuffer& midi);
    void processManualRequests (bool canRun, double blockPpq, juce::MidiBuffer& midi);

    // Returns the musical duration of the emitted stage in PPQ. A negative value
    // means that the sequence stopped and no further event should be scheduled.
    double emitCurrentStage (int offset, std::int64_t eventFrame, double basePpq,
                             double bpm, juce::MidiBuffer& midi);
    void emitAudition (int stepToPlay, int offset, juce::MidiBuffer& midi);
    void emitStageData (int stepToPlay, int offset, double durationSeconds,
                        juce::MidiBuffer& midi);
    void emitDueNoteOff (std::int64_t endFrameExclusive, std::int64_t blockStart,
                         int numSamples, juce::MidiBuffer& midi);
    void stopActiveNote (int offset, juce::MidiBuffer& midi);
    void setRunning (bool shouldRun) noexcept { running.store (shouldRun); }
    int nextStage (int from) const noexcept { return (from + 1) % numSteps; }
};
} // namespace le960
