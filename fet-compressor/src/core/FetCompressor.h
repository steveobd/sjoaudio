#pragma once

#include "ICompressor.h"

#include <array>
#include <vector>

// Fixed properties of the modelled unit, as opposed to its front-panel controls.
// This is the place to tune the sound.
struct FetCompressorModel
{
    struct RatioCurve
    {
        float ratio;
        float thresholdDb;          // dBFS, after input gain. Rises with ratio, as on the hardware.
        float fetBias = 0.15f;      // Even harmonics added as gain reduction deepens.
        float attackScale = 1.0f;
        float releaseScale = 1.0f;
        float quickReleaseScale = 1.0f;  // Extra scale for the first release stage only.
    };

    // Indexed by Ratio. All-buttons grabs late and starts to recover so quickly that the gain
    // follows the waveform. That causes most of its distortion, especially on bass. Fitted to
    // measurements of real units.
    std::array<RatioCurve, 5> curves { { { 4.0f, -18.0f },
                                         { 8.0f, -16.0f },
                                         { 12.0f, -15.0f },
                                         { 20.0f, -14.0f },
                                         { 16.0f, -20.0f, 0.15f, 8.0f, 0.5f, 0.15f } } };

    // The ratio at which the attack setting equals the measured attack time.
    // The feedback loop makes higher ratios proportionally faster.
    float attackReferenceRatio = 4.0f;

    // Program-dependent release. Sustained compression charges a slow memory. Release is quick
    // down to a share of that memory, then continues at the memory's own slower rate.
    float memoryChargeSeconds = 0.3f;
    float memoryReleaseScale = 3.0f;
    float memoryShare = 0.5f;

    // Saturation. Higher drive distorts sooner; each stage's ceiling is about 1 / drive.
    float fetDrive = 0.5f;
    float fetBiasHalfwayDb = 10.0f;  // Gain reduction at which half of fetBias applies.
    float amplifierDrive = 0.5f;
    float transformerDrive = 1.5f;
    float transformerCornerHz = 60.0f;  // The transformer saturates mostly below this.
    float dcBlockHz = 5.0f;

    float maxGainReductionDb = 60.0f;
    float gainSmoothingSeconds = 0.01f;
};

// Feedback compressor: the detector listens to the signal after gain reduction.
// Signal path: input gain, FET gain reduction, output gain, amplifier, transformer.
class FetCompressor final : public ICompressor
{
public:
    explicit FetCompressor (const FetCompressorModel& modelToUse = {});

    void prepare (double newSampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void setSettings (const CompressorSettings& newSettings) override;
    void process (float* const* channels, int numChannels, int numSamples) override;
    float getGainReductionDb() const override { return gainReductionDb; }
    int getLatencySamples() const override { return 0; }

private:
    struct ChannelState
    {
        float transformerLow = 0.0f;
        float dc = 0.0f;
    };

    const FetCompressorModel::RatioCurve& curve() const;
    void updateCoefficients();
    float smoothingCoefficient (float seconds) const;
    float lowpassCoefficient (float cornerHz) const;
    void advanceGainReduction (float detectorPeak);
    float applyOutputStage (float sample, ChannelState& state) const;

    const FetCompressorModel model;
    CompressorSettings settings;
    double sampleRate = 0.0;
    std::vector<ChannelState> channelStates;

    float slope = 0.0f;
    float attackCoefficient = 0.0f;
    float releaseCoefficient = 0.0f;
    float memoryChargeCoefficient = 0.0f;
    float memoryReleaseCoefficient = 0.0f;
    float gainCoefficient = 0.0f;
    float transformerCoefficient = 0.0f;
    float dcCoefficient = 0.0f;

    float targetInputGain = 1.0f;
    float targetOutputGain = 1.0f;
    float inputGain = 1.0f;
    float outputGain = 1.0f;
    float targetDriveScale = 1.0f;
    float driveScale = 1.0f;
    float gainReductionDb = 0.0f;  // Positive: 6 means 6 dB of reduction.
    float memoryDb = 0.0f;
};
