#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// A hardware-style button that sits lower and lights its lettering while engaged.
class PushButton final : public juce::Button
{
public:
    explicit PushButton (const juce::String& name) : juce::Button (name) {}
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
};
