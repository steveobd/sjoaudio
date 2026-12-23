#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

// A captioned rotary control with a printed scale, bound to one parameter.
class Knob final : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState& state, const char* parameterId,
          const juce::StringArray& scaleLabels, float diameter);

    void paint (juce::Graphics&) override;
    void resized() override;
    void parentHierarchyChanged() override;

private:
    class Dial final : public juce::Slider
    {
    public:
        Dial();
        void paint (juce::Graphics&) override;
    };

    const juce::String caption;
    const juce::StringArray labels;
    const float dialDiameter;
    Dial dial;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
};
