#pragma once

#include "core/ICompressor.h"

#include <juce_dsp/juce_dsp.h>

#include <memory>
#include <vector>

// Runs another compressor at a higher sample rate, so its distortion and fast gain changes
// do not fold back into the audible range.
class OversampledCompressor final : public ICompressor
{
public:
    // Doubles the rate until it reaches at least minimumInternalRate.
    OversampledCompressor (std::unique_ptr<ICompressor> compressorToWrap, double minimumInternalRate);

    void prepare (double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void setSettings (const CompressorSettings& settings) override { compressor->setSettings (settings); }
    void process (float* const* channels, int numChannels, int numSamples) override;
    float getGainReductionDb() const override { return compressor->getGainReductionDb(); }
    int getLatencySamples() const override;

private:
    const std::unique_ptr<ICompressor> compressor;
    const double minimumRate;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    std::vector<float*> oversampledChannels;
};
