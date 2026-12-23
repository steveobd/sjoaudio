#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace palette
{
inline const juce::Colour panelTop { 0xff2b2b2d };
inline const juce::Colour panelBottom { 0xff161617 };
inline const juce::Colour print { 0xffe9e7e1 };     // Silk-screened lettering.
inline const juce::Colour black { 0xff0b0b0c };
inline const juce::Colour highlight { 0xff4b4b4f };
inline const juce::Colour engaged { 0xffffb648 };
inline const juce::Colour meterCentre { 0xfffff0c4 };
inline const juce::Colour meterEdge { 0xffe2b765 };
inline const juce::Colour meterInk { 0xff241d14 };
inline const juce::Colour meterRed { 0xffb3261e };

inline juce::Font font (float height, bool bold = true)
{
    return juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain));
}
}
