#pragma once

#include "IGainReductionSource.h"
#include "Knob.h"
#include "Parameters.h"
#include "RatioButtons.h"
#include "VuMeter.h"

class PluginEditor final : public juce::AudioProcessorEditor
{
public:
    PluginEditor (juce::AudioProcessor& processor, Parameters& parameters, const IGainReductionSource& gainReduction);

    void resized() override;

private:
    // Laid out at a fixed size, then scaled to fit the window.
    class Faceplate final : public juce::Component
    {
    public:
        Faceplate (juce::AudioProcessorValueTreeState& state, const IGainReductionSource& gainReduction);

        void paint (juce::Graphics&) override;

    private:
        Knob input, output, attack, release, dirt;
        RatioButtons ratio;
        VuMeter meter;
    };

    Faceplate faceplate;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
