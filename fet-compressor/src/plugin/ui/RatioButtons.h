#pragma once

#include "PushButton.h"

#include <juce_audio_processors/juce_audio_processors.h>

// One push button per ratio, highest at the top, with the all-buttons mode below them.
// In all-buttons mode every button shows as pressed, as on the hardware.
class RatioButtons final : public juce::Component
{
public:
    explicit RatioButtons (juce::AudioParameterChoice& parameter);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void showSelection (int index);

    const juce::String caption;
    juce::OwnedArray<PushButton> buttons;  // Same order as the parameter's choices.
    juce::ParameterAttachment attachment;
};
