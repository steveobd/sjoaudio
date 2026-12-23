#pragma once

enum class Ratio { r4, r8, r12, r20, allButtons };

struct CompressorSettings
{
    float inputGainDb = 0.0f;   // Drives the signal into a fixed threshold.
    float outputGainDb = 0.0f;
    float attackSeconds = 0.0f;
    float releaseSeconds = 0.0f;
    Ratio ratio = Ratio::r4;
    float dirt = 0.0f;          // Extra saturation drive: 0 is none, 1 doubles it, 2 triples it.
};

class ICompressor
{
public:
    virtual ~ICompressor() = default;

    // Allocates. The other calls are safe on the audio thread.
    virtual void prepare (double sampleRate, int maxBlockSize, int numChannels) = 0;
    virtual void reset() = 0;
    virtual void setSettings (const CompressorSettings& settings) = 0;

    // Processes in place. All channels share one gain, so the stereo image stays put.
    virtual void process (float* const* channels, int numChannels, int numSamples) = 0;

    virtual float getGainReductionDb() const = 0;
    virtual int getLatencySamples() const = 0;
};
