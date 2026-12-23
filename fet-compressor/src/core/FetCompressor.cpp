#include "FetCompressor.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace
{
float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }

float gainToDb (float gain)
{
    return 20.0f * std::log10 (std::max (std::numeric_limits<float>::min(), gain));
}

// Soft clipper with unity gain for small signals. Bias makes it lopsided, which adds even harmonics.
class Saturator
{
public:
    Saturator (float driveToUse, float biasToUse)
        : drive (driveToUse), bias (biasToUse), offset (std::tanh (biasToUse)),
          normalise (1.0f / (driveToUse * (1.0f - offset * offset)))
    {
    }

    float operator() (float x) const { return (std::tanh (drive * x + bias) - offset) * normalise; }

private:
    float drive, bias, offset, normalise;
};
}

FetCompressor::FetCompressor (const FetCompressorModel& modelToUse) : model (modelToUse) {}

void FetCompressor::prepare (double newSampleRate, int, int numChannels)
{
    sampleRate = newSampleRate;
    channelStates.resize (static_cast<size_t> (numChannels));
    updateCoefficients();
    reset();
}

void FetCompressor::reset()
{
    gainReductionDb = 0.0f;
    memoryDb = 0.0f;
    inputGain = targetInputGain;
    outputGain = targetOutputGain;
    driveScale = targetDriveScale;
    std::fill (channelStates.begin(), channelStates.end(), ChannelState {});
}

void FetCompressor::setSettings (const CompressorSettings& newSettings)
{
    settings = newSettings;
    updateCoefficients();
}

const FetCompressorModel::RatioCurve& FetCompressor::curve() const
{
    return model.curves[static_cast<size_t> (settings.ratio)];
}

float FetCompressor::smoothingCoefficient (float seconds) const
{
    if (seconds <= 0.0f || sampleRate <= 0.0)
        return 1.0f;

    return static_cast<float> (1.0 - std::exp (-1.0 / (seconds * sampleRate)));
}

float FetCompressor::lowpassCoefficient (float cornerHz) const
{
    return smoothingCoefficient (1.0f / (2.0f * std::numbers::pi_v<float> * cornerHz));
}

void FetCompressor::updateCoefficients()
{
    const auto releaseSeconds = settings.releaseSeconds * curve().releaseScale;

    slope = 1.0f - 1.0f / curve().ratio;
    attackCoefficient = smoothingCoefficient (settings.attackSeconds * curve().attackScale
                                              * model.attackReferenceRatio / curve().ratio);
    releaseCoefficient = smoothingCoefficient (releaseSeconds * curve().quickReleaseScale);
    memoryChargeCoefficient = smoothingCoefficient (model.memoryChargeSeconds);
    memoryReleaseCoefficient = smoothingCoefficient (releaseSeconds * model.memoryReleaseScale);
    gainCoefficient = smoothingCoefficient (model.gainSmoothingSeconds);
    transformerCoefficient = lowpassCoefficient (model.transformerCornerHz);
    dcCoefficient = lowpassCoefficient (model.dcBlockHz);

    targetInputGain = dbToGain (settings.inputGainDb);
    targetOutputGain = dbToGain (settings.outputGainDb);
    targetDriveScale = 1.0f + settings.dirt;
}

// The feedback loop, for gain reduction g, input level x, threshold T and ratio R:
//
//     tau * dg/dt = (R - 1) * (x - g - T) - g
//
// Simulating it with last sample's output goes unstable at 1176 attack speeds, because
// the time constant is shorter than a sample. It is linear in dB, so it is solved exactly:
// g approaches (1 - 1/R) * (x - T) with time constant tau / R. That is stable at any speed.
void FetCompressor::advanceGainReduction (float detectorPeak)
{
    const auto overshootDb = gainToDb (detectorPeak) - curve().thresholdDb;
    const auto settledDb = std::min (model.maxGainReductionDb, std::max (0.0f, slope * overshootDb));

    if (settledDb > gainReductionDb)
        gainReductionDb += attackCoefficient * (settledDb - gainReductionDb);
    else
        gainReductionDb -= releaseCoefficient * std::max (0.0f, gainReductionDb - model.memoryShare * memoryDb);

    // Charges only while the signal is over the threshold, so it never slows a brief transient's release.
    if (settledDb > 0.0f && gainReductionDb > memoryDb)
        memoryDb += memoryChargeCoefficient * (gainReductionDb - memoryDb);
    else
        memoryDb -= memoryReleaseCoefficient * memoryDb;
}

float FetCompressor::applyOutputStage (float sample, ChannelState& state) const
{
    const Saturator amplifier (model.amplifierDrive * driveScale, 0.0f);
    const Saturator transformer (model.transformerDrive * driveScale, 0.0f);

    const auto amplified = amplifier (sample);

    state.transformerLow += transformerCoefficient * (amplified - state.transformerLow);
    const auto transformed = amplified - state.transformerLow + transformer (state.transformerLow);

    state.dc += dcCoefficient * (transformed - state.dc);
    return transformed - state.dc;
}

void FetCompressor::process (float* const* channels, int numChannels, int numSamples)
{
    for (int i = 0; i < numSamples; ++i)
    {
        inputGain += gainCoefficient * (targetInputGain - inputGain);
        outputGain += gainCoefficient * (targetOutputGain - outputGain);
        driveScale += gainCoefficient * (targetDriveScale - driveScale);

        auto peak = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto& sample = channels[ch][i];
            sample = std::isfinite (sample) ? sample * inputGain : 0.0f;  // NaN would stick in the filters.
            peak = std::max (peak, std::abs (sample));
        }

        advanceGainReduction (peak);

        const auto gain = dbToGain (-gainReductionDb);
        const auto biasAmount = gainReductionDb / (gainReductionDb + model.fetBiasHalfwayDb);
        const Saturator fet (model.fetDrive * driveScale, curve().fetBias * biasAmount);

        for (int ch = 0; ch < numChannels; ++ch)
            channels[ch][i] = applyOutputStage (fet (channels[ch][i] * gain) * outputGain,
                                                channelStates[static_cast<size_t> (ch)]);
    }
}
