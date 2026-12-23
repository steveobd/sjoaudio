#include "RatioButtons.h"

#include "Palette.h"

namespace
{
constexpr int kCaptionHeight = 16;
constexpr int kGap = 5;
}

RatioButtons::RatioButtons (juce::AudioParameterChoice& parameter)
    : caption (parameter.getName (64)),
      attachment (parameter, [this] (float index) { showSelection (juce::roundToInt (index)); })
{
    for (int i = 0; i < parameter.choices.size(); ++i)
    {
        auto* button = buttons.add (new PushButton (caption + " " + parameter.choices[i]));
        button->setButtonText (parameter.choices[i].upToFirstOccurrenceOf (":", false, false).toUpperCase());
        button->setTitle (caption + " " + parameter.choices[i]);
        button->onClick = [this, i] { attachment.setValueAsCompleteGesture (static_cast<float> (i)); };
        addAndMakeVisible (button);
    }

    attachment.sendInitialUpdate();
}

void RatioButtons::showSelection (int index)
{
    const auto allButtons = buttons.size() - 1;

    for (int i = 0; i < buttons.size(); ++i)
        buttons[i]->setToggleState (i == index || index == allButtons, juce::dontSendNotification);
}

void RatioButtons::resized()
{
    auto area = getLocalBounds().withTrimmedBottom (kCaptionHeight);
    const auto height = area.getHeight() / buttons.size();

    for (int i = buttons.size() - 2; i >= 0; --i)
        buttons[i]->setBounds (area.removeFromTop (height).withTrimmedBottom (kGap));

    buttons.getLast()->setBounds (area.removeFromTop (height).withTrimmedBottom (kGap));
}

void RatioButtons::paint (juce::Graphics& g)
{
    g.setColour (palette::print);
    g.setFont (palette::font (13.0f));
    g.drawText (caption.toUpperCase(), getLocalBounds().removeFromBottom (kCaptionHeight), juce::Justification::centred, false);
}
