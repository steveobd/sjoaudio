#include "Knob.h"

#include "Palette.h"

namespace
{
constexpr auto kPi = juce::MathConstants<float>::pi;
constexpr float kStartAngle = -0.78f * kPi;
constexpr float kEndAngle = 0.78f * kPi;
constexpr int kFlutes = 36;
constexpr int kCapFacets = 120;
constexpr float kCapProportion = 0.62f;
constexpr float kCaptionHeight = 16.0f;

float angleAt (float proportion) { return juce::jmap (proportion, kStartAngle, kEndAngle); }
}

Knob::Dial::Dial() : juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox)
{
    setRotaryParameters ({ kStartAngle + 2.0f * kPi, kEndAngle + 2.0f * kPi, true });
}

void Knob::Dial::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced (4.0f);
    const auto centre = bounds.getCentre();
    const auto radius = bounds.getWidth() * 0.5f;
    const auto angle = angleAt (static_cast<float> (valueToProportionOfLength (getValue())));

    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (bounds.translated (0.0f, 3.5f).expanded (0.5f));

    g.setGradientFill ({ palette::highlight, centre.x, bounds.getY(), palette::black, centre.x, bounds.getBottom(), false });
    g.fillEllipse (bounds);

    // The grip turns with the knob.
    for (int i = 0; i < kFlutes; ++i)
    {
        const auto a = angle + 2.0f * kPi * static_cast<float> (i) / kFlutes;
        g.setColour (i % 2 == 0 ? juce::Colours::black.withAlpha (0.7f) : juce::Colours::white.withAlpha (0.07f));
        g.drawLine ({ centre.getPointOnCircumference (radius * 0.86f, a), centre.getPointOnCircumference (radius * 0.99f, a) },
                    radius * 0.045f);
    }

    // Spun aluminium: the reflections stay put while the knob turns.
    const auto cap = radius * kCapProportion;
    for (int i = 0; i < kCapFacets; ++i)
    {
        const auto a = 2.0f * kPi * static_cast<float> (i) / kCapFacets;
        const auto shine = 0.66f + 0.22f * std::cos (2.0f * (a - 0.7f)) + 0.05f * std::cos (6.0f * a);
        juce::Path facet;
        facet.addPieSegment (centre.x - cap, centre.y - cap, cap * 2.0f, cap * 2.0f, a, a + 2.2f * kPi / kCapFacets, 0.0f);
        g.setColour (juce::Colour::greyLevel (shine));
        g.fillPath (facet);
    }
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (juce::Rectangle<float> (cap * 2.0f, cap * 2.0f).withCentre (centre), 1.0f);

    g.setColour (palette::print);
    g.drawLine ({ centre.getPointOnCircumference (cap + 1.0f, angle), centre.getPointOnCircumference (radius * 0.98f, angle) },
                juce::jmax (2.0f, radius * 0.06f));
    g.setColour (palette::black);
    g.drawLine ({ centre.getPointOnCircumference (cap * 0.45f, angle), centre.getPointOnCircumference (cap - 1.0f, angle) },
                juce::jmax (1.5f, radius * 0.04f));
}

Knob::Knob (juce::AudioProcessorValueTreeState& state, const char* parameterId,
            const juce::StringArray& scaleLabels, float diameter)
    : caption (state.getParameter (parameterId)->getName (64)),
      labels (scaleLabels),
      dialDiameter (diameter),
      attachment (state, parameterId, dial)
{
    dial.setTitle (caption);
    dial.setTextValueSuffix ((" " + state.getParameter (parameterId)->getLabel()).trimEnd());
    addAndMakeVisible (dial);
}

void Knob::resized()
{
    const auto area = getLocalBounds().toFloat().withTrimmedBottom (kCaptionHeight);
    dial.setBounds (juce::Rectangle<float> (dialDiameter, dialDiameter).withCentre (area.getCentre()).toNearestInt());
}

void Knob::parentHierarchyChanged()
{
    // The value pop-up is clipped to the component it lives in, and the knob itself is too small for it.
    dial.setPopupDisplayEnabled (true, true, getParentComponent());
}

void Knob::paint (juce::Graphics& g)
{
    const auto centre = dial.getBounds().toFloat().getCentre();
    const auto radius = dialDiameter * 0.5f;
    const auto labelHeight = radius > 40.0f ? 11.5f : 10.0f;

    g.setColour (palette::print);

    for (int i = 0; i < labels.size(); ++i)
    {
        const auto a = angleAt (static_cast<float> (i) / static_cast<float> (labels.size() - 1));
        g.drawLine ({ centre.getPointOnCircumference (radius, a), centre.getPointOnCircumference (radius + 5.0f, a) }, 1.3f);

        g.setFont (palette::font (labelHeight));
        g.drawText (labels[i], juce::Rectangle<float> (30.0f, 14.0f).withCentre (centre.getPointOnCircumference (radius + 12.0f + 2.5f * static_cast<float> (labels[i].length()), a)),
                    juce::Justification::centred, false);
    }

    g.setFont (palette::font (13.0f));
    g.drawText (caption.toUpperCase(), getLocalBounds().toFloat().removeFromBottom (kCaptionHeight),
                juce::Justification::centred, false);
}
