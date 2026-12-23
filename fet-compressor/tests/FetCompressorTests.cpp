#include "core/FetCompressor.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <memory>
#include <numbers>
#include <string>
#include <vector>

namespace
{
constexpr double kSampleRate = 48000.0;
constexpr double kFineSampleRate = 10.0e6;  // Resolves microsecond attacks.
const FetCompressorModel kModel;

int failures = 0;

void report (bool ok, const std::string& what, const std::string& detail)
{
    std::printf ("%s  %s: %s\n", ok ? "ok  " : "FAIL", what.c_str(), detail.c_str());
    failures += ok ? 0 : 1;
}

void expectNear (const std::string& what, double actual, double expected, double tolerance)
{
    report (std::abs (actual - expected) <= tolerance, what,  // False for NaN.
            std::to_string (actual) + " (expected " + std::to_string (expected) + " +/- " + std::to_string (tolerance) + ")");
}

void expectBetween (const std::string& what, double actual, double low, double high)
{
    report (actual >= low && actual <= high, what,
            std::to_string (actual) + " (expected " + std::to_string (low) + " to " + std::to_string (high) + ")");
}

float toGain (float db) { return std::pow (10.0f, db / 20.0f); }
double toDb (double gain) { return 20.0 * std::log10 (std::abs (gain)); }

const FetCompressorModel::RatioCurve& curveFor (Ratio ratio) { return kModel.curves[static_cast<size_t> (ratio)]; }

CompressorSettings settingsFor (Ratio ratio)
{
    CompressorSettings s;
    s.attackSeconds = 100.0e-6f;
    s.releaseSeconds = 0.2f;
    s.ratio = ratio;
    return s;
}

std::unique_ptr<ICompressor> make (const CompressorSettings& s, double sampleRate = kSampleRate,
                                   const FetCompressorModel& model = kModel)
{
    auto c = std::make_unique<FetCompressor> (model);
    c->setSettings (s);
    c->prepare (sampleRate, 1, 2);
    return c;
}

// Feeds a constant level and returns the last output sample.
float feed (ICompressor& c, float level, int samples)
{
    float sample = 0.0f;
    float* channels[] { &sample };
    for (int i = 0; i < samples; ++i)
    {
        sample = level;
        c.process (channels, 1, 1);
    }
    return sample;
}

// Level after gain reduction, which is what the threshold and ratio describe.
float settledLevelDb (const CompressorSettings& s, float inputDb)
{
    auto c = make (s);
    feed (*c, toGain (inputDb), static_cast<int> (kSampleRate));
    return inputDb + s.inputGainDb - c->getGainReductionDb();
}

// Amplitudes of harmonics 0 (DC) to 5 of a settled sine.
std::vector<double> harmonics (ICompressor& c, double frequency, float level)
{
    const auto total = static_cast<int> (kSampleRate);  // Whole cycles for whole-number frequencies.
    std::vector<double> re (6), im (6), result;

    for (int i = 0; i < 3 * total; ++i)
    {
        const auto phase = 2.0 * std::numbers::pi * frequency * i / kSampleRate;
        const auto out = feed (c, level * static_cast<float> (std::sin (phase)), 1);
        for (size_t h = 0; h < re.size() && i >= 2 * total; ++h)
        {
            re[h] += out * std::cos (static_cast<double> (h) * phase);
            im[h] += out * std::sin (static_cast<double> (h) * phase);
        }
    }

    for (size_t h = 0; h < re.size(); ++h)
        result.push_back (std::hypot (re[h], im[h]) * (h == 0 ? 1.0 : 2.0) / total);
    return result;
}

double distortionPercent (const std::vector<double>& h)
{
    auto sum = 0.0;
    for (size_t i = 2; i < h.size(); ++i)
        sum += h[i] * h[i];
    return 100.0 * std::sqrt (sum) / h[1];
}

// Seconds until gain reduction passes the given level, attacking or releasing.
double secondsToReach (ICompressor& c, float level, float targetDb, bool rising, double sampleRate)
{
    const auto limit = static_cast<int> (sampleRate * 10.0);
    for (int i = 1; i <= limit; ++i)
    {
        feed (c, level, 1);
        if (rising ? c.getGainReductionDb() >= targetDb : c.getGainReductionDb() <= targetDb)
            return i / sampleRate;
    }
    return std::numeric_limits<double>::infinity();
}

void testStaticCurves()
{
    for (int i = 0; i < static_cast<int> (kModel.curves.size()); ++i)
    {
        const auto ratio = static_cast<Ratio> (i);
        const auto s = settingsFor (ratio);
        const auto& curve = curveFor (ratio);
        const auto name = ratio == Ratio::allButtons ? std::string ("all-buttons ")
                                                     : std::to_string (static_cast<int> (curve.ratio)) + ":1 ";

        expectNear (name + "is transparent below threshold",
                    settledLevelDb (s, curve.thresholdDb - 6.0f), curve.thresholdDb - 6.0f, 0.01);

        const auto rise = settledLevelDb (s, curve.thresholdDb + 12.0f) - settledLevelDb (s, curve.thresholdDb + 2.0f);
        expectNear (name + "measured ratio", 10.0 / rise, curve.ratio, curve.ratio * 0.01);
    }
}

void testGainControls()
{
    auto s = settingsFor (Ratio::r4);
    const auto threshold = curveFor (Ratio::r4).thresholdDb;

    s.inputGainDb = 12.0f;
    expectNear ("12 dB of input at threshold comes out 3 dB up at 4:1", settledLevelDb (s, threshold), threshold + 3.0, 0.05);

    s.inputGainDb = 0.0f;
    expectNear ("quiet signals pass at unity gain", toDb (harmonics (*make (s), 1000.0, toGain (-50.0f))[1]), -50.0, 0.05);

    s.outputGainDb = 12.0f;
    expectNear ("output is plain gain", toDb (harmonics (*make (s), 1000.0, toGain (-50.0f))[1]), -38.0, 0.05);
}

void testAttack()
{
    const auto settled = 1.0f - std::exp (-1.0f);

    for (const auto attack : { 20.0e-6f, 800.0e-6f })
        for (const auto ratio : { Ratio::r4, Ratio::r20, Ratio::allButtons })
        {
            auto s = settingsFor (ratio);
            s.attackSeconds = attack;
            const auto& curve = curveFor (ratio);
            const auto finalDb = (1.0f - 1.0f / curve.ratio) * (0.0f - curve.thresholdDb);
            const auto expected = 1.0e6 * attack * curve.attackScale * kModel.attackReferenceRatio / curve.ratio;

            auto c = make (s, kFineSampleRate);
            expectNear ("attack microseconds, ratio " + std::to_string (static_cast<int> (curve.ratio)),
                        1.0e6 * secondsToReach (*c, 1.0f, finalDb * settled, true, kFineSampleRate), expected, expected * 0.05);
        }
}

void testProgramDependentRelease()
{
    // Seconds to recover to the given share of the gain reduction reached.
    const auto recover = [] (float release, double loudSeconds, float share)
    {
        auto s = settingsFor (Ratio::r4);
        s.releaseSeconds = release;
        auto c = make (s);
        feed (*c, 1.0f, static_cast<int> (kSampleRate * loudSeconds));
        return secondsToReach (*c, 0.0f, c->getGainReductionDb() * share, false, kSampleRate);
    };

    for (const auto release : { 0.05f, 1.1f })
        expectNear ("release seconds after a transient", recover (release, 0.005, std::exp (-1.0f)), release, release * 0.05);

    expectBetween ("sustained compression recovers this many times slower",
                   recover (0.2f, 2.0, 0.1f) / recover (0.2f, 0.005, 0.1f), 1.8, 4.0);
}

void testCharacter()
{
    const auto distortion = [] (Ratio ratio, float inputDb)
    {
        auto s = settingsFor (ratio);
        s.releaseSeconds = 1.1f;
        return harmonics (*make (s), 1000.0, toGain (inputDb));
    };

    const auto quiet = distortion (Ratio::r4, -40.0f);
    const auto working = distortion (Ratio::r4, -6.0f);

    expectBetween ("quiet distortion %", distortionPercent (quiet), 0.0, 0.05);
    expectBetween ("distortion % at 9 dB of reduction", distortionPercent (working), 0.1, 1.0);
    expectBetween ("compression adds mostly 2nd harmonic: 2nd / 3rd", working[2] / working[3], 1.0, 1000.0);
    expectNear ("no DC offset", working[0], 0.0, 1.0e-4);

    auto uncompressed = kModel;
    uncompressed.curves[0].thresholdDb = 100.0f;
    const auto s = settingsFor (Ratio::r4);
    const auto low = distortionPercent (harmonics (*make (s, kSampleRate, uncompressed), 40.0, 0.5f));
    const auto mid = distortionPercent (harmonics (*make (s, kSampleRate, uncompressed), 1000.0, 0.5f));
    expectBetween ("transformer distorts lows more: 40 Hz / 1 kHz", low / mid, 1.5, 20.0);
}

// Against measurements of real units:
// fastest attack, 7 dB of gain reduction, release at 7 and 5 on the dial (the range producers use).
// Real units vary, so this allows 40% either way.
void testAllButtonsMatchesHardware()
{
    struct Measurement { double frequency; float releaseSeconds; double hardwarePercent; };
    constexpr float position7 = 0.05f, position5 = 0.14f;

    for (const auto& m : { Measurement { 1000.0, position7, 2.39 }, Measurement { 1000.0, position5, 0.70 },
                           Measurement { 50.0, position7, 22.1 }, Measurement { 50.0, position5, 7.2 } })
    {
        auto s = settingsFor (Ratio::allButtons);
        s.attackSeconds = 20.0e-6f;
        s.releaseSeconds = m.releaseSeconds;

        // Finds the input level that gives 7 dB on average, as a meter would show it.
        auto low = -20.0f, high = 20.0f;
        while (high - low > 0.05f)
        {
            const auto level = 0.5f * (low + high);
            auto c = make (s);
            auto sum = 0.0;
            for (int i = 0; i < static_cast<int> (2.0 * kSampleRate); ++i)
            {
                feed (*c, toGain (level) * static_cast<float> (std::sin (2.0 * std::numbers::pi * m.frequency * i / kSampleRate)), 1);
                sum += i >= static_cast<int> (kSampleRate) ? c->getGainReductionDb() : 0.0;
            }
            (sum / kSampleRate > 7.0 ? high : low) = level;
        }

        expectBetween ("all-buttons distortion vs hardware, " + std::to_string (static_cast<int> (m.frequency)) + " Hz, release "
                           + std::to_string (m.releaseSeconds).substr (0, 4) + " s",
                       distortionPercent (harmonics (*make (s), m.frequency, toGain (low))) / m.hardwarePercent, 0.6, 1.4);
    }
}

void testDirt()
{
    auto s = settingsFor (Ratio::r4);
    s.releaseSeconds = 1.1f;
    const auto clean = harmonics (*make (s), 1000.0, toGain (-6.0f));

    auto previousDistortion = distortionPercent (clean);
    for (const auto dirt : { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f })
    {
        s.dirt = dirt;
        const auto dirty = harmonics (*make (s), 1000.0, toGain (-6.0f));
        const auto name = "dirt " + std::to_string (static_cast<int> (dirt));
        expectBetween (name + " distorts more than the step below, ratio", distortionPercent (dirty) / previousDistortion, 1.2, 5.0);
        expectBetween (name + " roughly keeps the level, change in dB", toDb (dirty[1] / clean[1]), -1.5, 0.1);
        previousDistortion = distortionPercent (dirty);
    }
    expectNear ("full dirt leaves quiet signals at unity gain", toDb (harmonics (*make (s), 1000.0, toGain (-50.0f))[1]), -50.0, 0.05);

    // Jump to full at the crest of a loud low note, where the output is otherwise nearly still.
    s.dirt = 0.0f;
    auto c = make (s);
    constexpr int cycle = 480;
    constexpr int switchAt = 100 * cycle + cycle / 4;
    auto previous = 0.0f, largestStep = 0.0f, stepAtSwitch = 0.0f;
    for (int i = 0; i < 102 * cycle; ++i)
    {
        if (i == switchAt)
        {
            s.dirt = 5.0f;
            c->setSettings (s);
        }
        const auto out = feed (*c, 0.5f * static_cast<float> (std::sin (2.0 * std::numbers::pi * i / cycle)), 1);
        const auto step = std::abs (out - previous);
        if (i >= switchAt && i < switchAt + 5)
            stepAtSwitch = std::max (stepAtSwitch, step);
        else if (i > 50 * cycle && i < switchAt)
            largestStep = std::max (largestStep, step);
        previous = out;
    }
    expectBetween ("jumping to full dirt does not click: step / normal step", stepAtSwitch / largestStep, 0.0, 0.5);
}

void testFastestSettingsStayStable()
{
    auto s = settingsFor (Ratio::r20);
    s.attackSeconds = 20.0e-6f;
    s.releaseSeconds = 0.05f;
    auto c = make (s, 44100.0);

    auto previous = 0.0f;
    auto largestDrop = 0.0f;
    for (int i = 0; i < 1000; ++i)
    {
        feed (*c, 1.0f, 1);
        largestDrop = std::max (largestDrop, previous - c->getGainReductionDb());
        previous = c->getGainReductionDb();
    }
    expectNear ("gain reduction does not oscillate", largestDrop, 0.0, 0.05);
}

void testStereoLink()
{
    auto c = make (settingsFor (Ratio::r8));
    auto leftPower = 0.0, rightPower = 0.0;
    for (int i = 0; i < static_cast<int> (kSampleRate); ++i)
    {
        const auto sine = static_cast<float> (std::sin (2.0 * std::numbers::pi * 1000.0 * i / kSampleRate));
        float left = sine, right = 0.1f * sine;
        float* channels[] { &left, &right };
        c->process (channels, 2, 1);
        leftPower += left * left;
        rightPower += right * right;
    }
    expectNear ("20 dB stereo balance is preserved", 10.0 * std::log10 (leftPower / rightPower), 20.0, 0.1);
}

void testRecoversFromBadSamples()
{
    for (const auto bad : { std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity() })
    {
        auto c = make (settingsFor (Ratio::r4));
        feed (*c, bad, 10);
        expectNear ("recovers after a NaN or infinite sample", toDb (harmonics (*c, 1000.0, toGain (-40.0f))[1]), -40.0, 0.05);
    }
}
}

int main()
{
    testStaticCurves();
    testGainControls();
    testAttack();
    testProgramDependentRelease();
    testCharacter();
    testAllButtonsMatchesHardware();
    testDirt();
    testFastestSettingsStayStable();
    testStereoLink();
    testRecoversFromBadSamples();

    std::printf ("\n%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
