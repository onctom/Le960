#include "PluginProcessor.h"

#include "PluginEditor.h"

namespace le960
{
Le960AudioProcessor::Le960AudioProcessor()
    : juce::AudioProcessor (BusesProperties()),
      parameters (*this)
{
}

void Le960AudioProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
}

void Le960AudioProcessor::releaseResources()
{
}

bool Le960AudioProcessor::isBusesLayoutSupported (const BusesLayout&) const
{
    return true;
}

void Le960AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                        juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    HostTiming timing;

    if (auto* currentPlayHead = getPlayHead())
    {
        if (const auto position = currentPlayHead->getPosition())
        {
            const auto bpm = position->getBpm();
            const auto ppq = position->getPpqPosition();
            timing.available = bpm.hasValue() && ppq.hasValue();
            timing.playing = position->getIsPlaying();
            timing.bpm = bpm.hasValue() ? *bpm : 120.0;
            timing.ppqPosition = ppq.hasValue() ? *ppq : 0.0;
        }
    }

    // Keep incoming performance data intact and add sample-stamped sequencer events.
    engine.process (buffer.getNumSamples(), timing, parameters.snapshot(), midiMessages);
}

juce::AudioProcessorEditor* Le960AudioProcessor::createEditor()
{
    return new Le960AudioProcessorEditor (*this);
}

void Le960AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto state = parameters.apvts.copyState(); state.isValid())
        if (auto xml = state.createXml())
            copyXmlToBinary (*xml, destData);
}

void Le960AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto state = getXmlFromBinary (data, sizeInBytes); state != nullptr)
        if (state->hasTagName (parameters.apvts.state.getType()))
            parameters.apvts.replaceState (juce::ValueTree::fromXml (*state));

    engine.reset();
}
} // namespace le960

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new le960::Le960AudioProcessor();
}
