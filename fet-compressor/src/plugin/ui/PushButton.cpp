#include "PushButton.h"

#include "Palette.h"

void PushButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    const auto pressed = down || getToggleState();
    const auto well = getLocalBounds().toFloat().reduced (1.0f);
    const auto cap = pressed ? well.reduced (3.0f) : well.reduced (1.5f).withTrimmedBottom (2.0f);

    g.setColour (juce::Colours::black);
    g.fillRoundedRectangle (well, 3.0f);

    const auto top = pressed ? palette::black.brighter (0.08f) : palette::highlight.brighter (highlighted ? 0.25f : 0.1f);
    const auto bottom = pressed ? palette::black.brighter (0.16f) : palette::panelTop;
    g.setGradientFill ({ top, cap.getX(), cap.getY(), bottom, cap.getX(), cap.getBottom(), false });
    g.fillRoundedRectangle (cap, 2.0f);

    g.setColour (pressed ? palette::engaged : palette::print);
    g.setFont (palette::font (13.0f));
    g.drawText (getButtonText(), cap, juce::Justification::centred, false);
}
