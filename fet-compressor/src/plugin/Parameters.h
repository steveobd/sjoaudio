#pragma once

#include "core/ICompressor.h"

#include <juce_audio_processors/juce_audio_processors.h>

// Stored in Logic projects: never rename these.
namespace ParameterIds
{
inline constexpr auto input = "input";
inline constexpr auto output = "output";
inline constexpr auto attack = "attack";
inline constexpr auto release = "release";
inline constexpr auto ratio = "ratio";
inline constexpr auto dirt = "dirty";  // Was an on/off button, where on is the same as 1 now.
}

// The plugin's host-visible controls, and their translation to compressor settings.
class Parameters
{
public:
    explicit Parameters (juce::AudioProcessor& processor);

    // Safe to call from the audio thread.
    CompressorSettings getSettings() const;

    juce::AudioProcessorValueTreeState state;

private:
    const std::atomic<float>& input;
    const std::atomic<float>& output;
    const std::atomic<float>& attack;
    const std::atomic<float>& release;
    const std::atomic<float>& ratio;
    const std::atomic<float>& dirt;
};
