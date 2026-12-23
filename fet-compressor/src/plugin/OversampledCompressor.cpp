#include "OversampledCompressor.h"

OversampledCompressor::OversampledCompressor (std::unique_ptr<ICompressor> compressorToWrap, double minimumInternalRate)
    : compressor (std::move (compressorToWrap)), minimumRate (minimumInternalRate)
{
}

void OversampledCompressor::prepare (double sampleRate, int maxBlockSize, int numChannels)
{
    size_t doublings = 0;
    while (sampleRate * static_cast<double> (1 << doublings) < minimumRate)
        ++doublings;

    using Filters = juce::dsp::Oversampling<float>;
    oversampling = std::make_unique<Filters> (static_cast<size_t> (numChannels), doublings,
                                              Filters::filterHalfBandFIREquiripple, true, true);
    oversampling->initProcessing (static_cast<size_t> (maxBlockSize));
    oversampledChannels.resize (static_cast<size_t> (numChannels));

    const auto factor = static_cast<int> (oversampling->getOversamplingFactor());
    compressor->prepare (sampleRate * factor, maxBlockSize * factor, numChannels);
}

void OversampledCompressor::reset()
{
    if (oversampling != nullptr)
        oversampling->reset();

    compressor->reset();
}

int OversampledCompressor::getLatencySamples() const
{
    return oversampling != nullptr ? juce::roundToInt (oversampling->getLatencyInSamples()) : 0;
}

void OversampledCompressor::process (float* const* channels, int numChannels, int numSamples)
{
    juce::dsp::AudioBlock<float> block (channels, static_cast<size_t> (numChannels), static_cast<size_t> (numSamples));
    auto oversampled = oversampling->processSamplesUp (block);

    for (size_t ch = 0; ch < oversampledChannels.size(); ++ch)
        oversampledChannels[ch] = oversampled.getChannelPointer (ch);

    compressor->process (oversampledChannels.data(), numChannels, static_cast<int> (oversampled.getNumSamples()));
    oversampling->processSamplesDown (block);
}
