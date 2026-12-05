#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "PatchIO.h"
#include "Presets.h"

ChainReactionAudioProcessor::ChainReactionAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    engine.setPatch (Presets::byName ("Dub Techno Drift"));
}

void ChainReactionAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
}

bool ChainReactionAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    return true;
}

void ChainReactionAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    // Standalone's playhead reports a fixed host BPM that would ignore the UI slider.
    // Only sync tempo/transport when running inside a DAW.
    if (wrapperType != wrapperType_Standalone)
    {
        if (auto* ph = getPlayHead())
        {
            if (auto pos = ph->getPosition())
            {
                if (auto bpm = pos->getBpm())
                    engine.setHostTempo (*bpm);
                else
                    engine.setHostTempo (0.0);
                engine.setHostPlaying (pos->getIsPlaying());
            }
        }
    }
    else
    {
        engine.setHostTempo (0.0);
        engine.setHostPlaying (false);
    }

    engine.process (buffer, midi);
}

juce::AudioProcessorEditor* ChainReactionAudioProcessor::createEditor()
{
    return new ChainReactionAudioProcessorEditor (*this);
}

void ChainReactionAudioProcessor::setCurrentProgram (int index)
{
    const auto names = Presets::names();
    currentProgram = juce::jlimit (0, names.size() - 1, index);
    engine.setPatch (Presets::byName (names[currentProgram]));
}

const juce::String ChainReactionAudioProcessor::getProgramName (int index)
{
    const auto names = Presets::names();
    if (juce::isPositiveAndBelow (index, names.size()))
        return names[index];
    return {};
}

void ChainReactionAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto xml = PatchIO::toXml (engine.getPatch());
    xml->setAttribute ("program", currentProgram);
    copyXmlToBinary (*xml, destData);
}

void ChainReactionAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr)
        return;

    Patch patch;
    if (! PatchIO::fromXml (*xml, patch))
        return;

    currentProgram = xml->getIntAttribute ("program", 0);
    engine.setPatch (patch);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ChainReactionAudioProcessor();
}
