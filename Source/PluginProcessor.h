#pragma once

#include "Parameters.h"
#include "SequencerEngine.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace le960
{
class Le960AudioProcessor final : public juce::AudioProcessor
{
public:
    Le960AudioProcessor();
    ~Le960AudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Le960"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return true; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& valueTreeState() noexcept { return parameters.apvts; }
    SequencerSnapshot snapshot() const noexcept { return parameters.snapshot(); }

    void requestStep (int step) { engine.requestSet (step); }
    void requestShift() { engine.requestShift(); }
    int currentStep() const noexcept { return engine.getCurrentStep(); }
    bool sequencerRunning() const noexcept { return engine.isRunning(); }
    bool hostClockActive() const noexcept { return engine.isHostClockActive(); }

private:
    Parameters parameters;
    SequencerEngine engine;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Le960AudioProcessor)
};
} // namespace le960
