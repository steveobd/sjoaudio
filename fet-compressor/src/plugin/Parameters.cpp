#include "Parameters.h"

namespace
{
namespace ids = ParameterIds;

// The plugin version a parameter first appeared in. Keeps automation in older projects intact.
constexpr int kVersionHint = 1;
constexpr int kDirtVersionHint = 2;

struct Control { float min, max, initial; };

constexpr Control kInputDb { -24.0f, 36.0f, 0.0f };
constexpr Control kOutputDb { -36.0f, 24.0f, 0.0f };
constexpr Control kAttackMicroseconds { 20.0f, 800.0f, 200.0f };
constexpr Control kReleaseMilliseconds { 50.0f, 1100.0f, 250.0f };
constexpr Control kDirt { 0.0f, 5.0f, 0.0f };
constexpr float kGainStepDb = 0.1f;
constexpr float kDirtStep = 0.1f;

const juce::StringArray kRatioNames { "4:1", "8:1", "12:1", "20:1", "All" };  // Same order as Ratio.

// As on the hardware, turning a time control up makes it faster.
juce::NormalisableRange<float> fasterClockwise (const Control& c)
{
    return { c.min, c.max,
             [] (float min, float max, float position) { return max * std::pow (min / max, position); },
             [] (float min, float max, float value) { return std::log (juce::jlimit (min, max, value) / max) / std::log (min / max); } };
}

std::unique_ptr<juce::AudioParameterFloat> makeFloat (const char* id, const juce::String& name, const Control& c,
                                                     const juce::NormalisableRange<float>& range,
                                                     const juce::String& unit, int decimals, int versionHint = kVersionHint)
{
    return std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { id, versionHint }, name, range, c.initial,
        juce::AudioParameterFloatAttributes()
            .withLabel (unit)
            .withStringFromValueFunction ([decimals] (float value, int) { return juce::String (value, decimals); }));
}

juce::AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    return {
        makeFloat (ids::input, "Input", kInputDb, { kInputDb.min, kInputDb.max, kGainStepDb }, "dB", 1),
        makeFloat (ids::output, "Output", kOutputDb, { kOutputDb.min, kOutputDb.max, kGainStepDb }, "dB", 1),
        makeFloat (ids::attack, "Attack", kAttackMicroseconds, fasterClockwise (kAttackMicroseconds), "us", 0),
        makeFloat (ids::release, "Release", kReleaseMilliseconds, fasterClockwise (kReleaseMilliseconds), "ms", 0),
        std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { ids::ratio, kVersionHint }, "Ratio", kRatioNames, 0),
        makeFloat (ids::dirt, "Dirt", kDirt, { kDirt.min, kDirt.max, kDirtStep }, {}, 1, kDirtVersionHint)
    };
}
}

Parameters::Parameters (juce::AudioProcessor& processor)
    : state (processor, nullptr, "FetCompressor", makeLayout()),
      input (*state.getRawParameterValue (ids::input)),
      output (*state.getRawParameterValue (ids::output)),
      attack (*state.getRawParameterValue (ids::attack)),
      release (*state.getRawParameterValue (ids::release)),
      ratio (*state.getRawParameterValue (ids::ratio)),
      dirt (*state.getRawParameterValue (ids::dirt))
{
}

CompressorSettings Parameters::getSettings() const
{
    CompressorSettings s;
    s.inputGainDb = input.load();
    s.outputGainDb = output.load();
    s.attackSeconds = attack.load() * 1.0e-6f;
    s.releaseSeconds = release.load() * 1.0e-3f;
    s.ratio = static_cast<Ratio> (juce::jlimit (0, kRatioNames.size() - 1, juce::roundToInt (ratio.load())));
    s.dirt = dirt.load();
    return s;
}
