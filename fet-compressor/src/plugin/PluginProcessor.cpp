#include "PluginProcessor.h"

#include "OversampledCompressor.h"
#include "core/FetCompressor.h"
#include "ui/PluginEditor.h"

namespace
{
constexpr double kMinimumInternalRate = 705600.0;  // 16x at 44.1 and 48 kHz, 8x at 88.2 and 96 kHz.
}

PluginProcessor::PluginProcessor (std::unique_ptr<ICompressor> compressorToUse)
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      compressor (std::move (compressorToUse)),
      parameters (*this)
{
}

void PluginProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    compressor->setSettings (parameters.getSettings());
    compressor->prepare (sampleRate, samplesPerBlock, getTotalNumOutputChannels());

    const auto latency = compressor->getLatencySamples();
    setLatencySamples (latency);

    bypassDelay.setMaximumDelayInSamples (juce::jmax (1, latency));
    bypassDelay.prepare ({ sampleRate, static_cast<juce::uint32> (samplesPerBlock),
                           static_cast<juce::uint32> (getTotalNumOutputChannels()) });
    bypassDelay.setDelay (static_cast<float> (latency));
}

void PluginProcessor::reset()
{
    compressor->reset();
    bypassDelay.reset();
    meterDb = 0.0f;
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();

    return output == layouts.getMainInputChannelSet()
        && (output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo());
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // Keep the delay fed, so switching to bypass continues from the right audio.
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            bypassDelay.pushSample (ch, buffer.getSample (ch, i));
            bypassDelay.popSample (ch);
        }

    compressor->setSettings (parameters.getSettings());
    compressor->process (buffer.getArrayOfWritePointers(), buffer.getNumChannels(), buffer.getNumSamples());
    meterDb = compressor->getGainReductionDb();
}

void PluginProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            bypassDelay.pushSample (ch, buffer.getSample (ch, i));
            buffer.setSample (ch, i, bypassDelay.popSample (ch));
        }

    meterDb = 0.0f;
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this, parameters, *this);
}

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (const auto xml = parameters.state.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);

    if (xml != nullptr && xml->hasTagName (parameters.state.state.getType()))
        parameters.state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor (std::make_unique<OversampledCompressor> (std::make_unique<FetCompressor>(), kMinimumInternalRate));
}
