#pragma once

#include "IGainReductionSource.h"

#include <juce_gui_basics/juce_gui_basics.h>

// Shows gain reduction on a VU scale: the needle rests at 0 and falls back as compression deepens.
class VuMeter final : public juce::Component, private juce::Timer
{
public:
    explicit VuMeter (const IGainReductionSource& sourceToShow);

    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;

    const IGainReductionSource& source;
    float shownDb = 0.0f;
};
