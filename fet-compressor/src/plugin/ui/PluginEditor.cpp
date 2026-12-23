#include "PluginEditor.h"

#include "Palette.h"

namespace
{
constexpr int kWidth = 1110;
constexpr int kHeight = 240;
constexpr float kMinScale = 0.7f;
constexpr float kMaxScale = 2.0f;

constexpr float kLargeDial = 112.0f;
constexpr float kSmallDial = 50.0f;

const juce::Rectangle<int> kInputArea { 52, 24, 180, 194 };
const juce::Rectangle<int> kOutputArea { 238, 24, 180, 194 };
const juce::Rectangle<int> kAttackArea { 432, 14, 120, 102 };
const juce::Rectangle<int> kReleaseArea { 432, 120, 120, 102 };
const juce::Rectangle<int> kRatioArea { 580, 28, 54, 190 };
const juce::Rectangle<int> kMeterArea { 672, 26, 256, 152 };
const juce::Rectangle<int> kNameArea { 672, 184, 256, 20 };
const juce::Rectangle<int> kMakerArea { 672, 203, 256, 14 };
const juce::Rectangle<int> kVersionArea { 1008, 219, 80, 14 };  // Clear of the resize handle.
const juce::Rectangle<int> kDirtArea { 944, 69, 120, 102 };

constexpr int kGainLabels = 11;
constexpr int kTimeLabels = 7;
constexpr int kDirtLabels = 6;

// Evenly spaced whole numbers across the parameter's range.
juce::StringArray valueScale (juce::AudioProcessorValueTreeState& state, const char* id, int count)
{
    const auto range = state.getParameterRange (id);
    juce::StringArray labels;
    for (int i = 0; i < count; ++i)
        labels.add (juce::String (juce::roundToInt (range.convertFrom0to1 (static_cast<float> (i) / static_cast<float> (count - 1)))));
    return labels;
}

// The hardware's 1 (slowest) to 7 (fastest). Dragging shows the actual time.
juce::StringArray timeScale()
{
    juce::StringArray labels;
    for (int i = 1; i <= kTimeLabels; ++i)
        labels.add (juce::String (i));
    return labels;
}

void drawScrew (juce::Graphics& g, juce::Point<float> centre, float slotAngle)
{
    const auto head = juce::Rectangle<float> (17.0f, 17.0f).withCentre (centre);
    g.setGradientFill ({ juce::Colour::greyLevel (0.75f), head.getX(), head.getY(),
                         juce::Colour::greyLevel (0.3f), head.getRight(), head.getBottom(), false });
    g.fillEllipse (head);
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.drawEllipse (head, 1.0f);
    for (const auto a : { slotAngle, slotAngle + juce::MathConstants<float>::halfPi })
        g.drawLine ({ centre.getPointOnCircumference (5.0f, a), centre.getPointOnCircumference (-5.0f, a) }, 2.0f);
}
}

PluginEditor::Faceplate::Faceplate (juce::AudioProcessorValueTreeState& state, const IGainReductionSource& gainReduction)
    : input (state, ParameterIds::input, valueScale (state, ParameterIds::input, kGainLabels), kLargeDial),
      output (state, ParameterIds::output, valueScale (state, ParameterIds::output, kGainLabels), kLargeDial),
      attack (state, ParameterIds::attack, timeScale(), kSmallDial),
      release (state, ParameterIds::release, timeScale(), kSmallDial),
      dirt (state, ParameterIds::dirt, valueScale (state, ParameterIds::dirt, kDirtLabels), kSmallDial),
      ratio (*dynamic_cast<juce::AudioParameterChoice*> (state.getParameter (ParameterIds::ratio))),
      meter (gainReduction)
{
    setSize (kWidth, kHeight);

    const std::pair<juce::Component&, juce::Rectangle<int>> layout[] {
        { input, kInputArea }, { output, kOutputArea }, { attack, kAttackArea },
        { release, kReleaseArea }, { ratio, kRatioArea }, { meter, kMeterArea }, { dirt, kDirtArea }
    };

    for (const auto& [component, area] : layout)
    {
        addAndMakeVisible (component);
        component.setBounds (area);
    }
}

void PluginEditor::Faceplate::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    g.setGradientFill ({ palette::panelTop, 0.0f, 0.0f, palette::panelBottom, 0.0f, area.getBottom(), false });
    g.fillRect (area);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.fillRect (area.withHeight (1.0f));

    const auto margin = 24.0f;
    drawScrew (g, { margin, 44.0f }, 0.4f);
    drawScrew (g, { margin, area.getBottom() - 44.0f }, 1.1f);
    drawScrew (g, { area.getRight() - margin, 44.0f }, 0.9f);
    drawScrew (g, { area.getRight() - margin, area.getBottom() - 44.0f }, 0.2f);

    g.setColour (palette::print);
    g.setFont (palette::font (16.0f).withExtraKerningFactor (0.12f));
    g.drawText (juce::String (JucePlugin_Name).toUpperCase(), kNameArea, juce::Justification::centred, false);
    g.setColour (palette::print.withAlpha (0.65f));
    g.setFont (palette::font (10.5f).withExtraKerningFactor (0.2f));
    g.drawText (juce::String (JucePlugin_Manufacturer).toUpperCase(), kMakerArea, juce::Justification::centred, false);
    g.setFont (palette::font (10.5f));
    g.drawText ("v" JucePlugin_VersionString, kVersionArea, juce::Justification::centredRight, false);
}

PluginEditor::PluginEditor (juce::AudioProcessor& processorToEdit, Parameters& parameters, const IGainReductionSource& gainReduction)
    : AudioProcessorEditor (processorToEdit), faceplate (parameters.state, gainReduction)
{
    addAndMakeVisible (faceplate);

    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio (static_cast<double> (kWidth) / kHeight);
    setResizeLimits (juce::roundToInt (kWidth * kMinScale), juce::roundToInt (kHeight * kMinScale),
                     juce::roundToInt (kWidth * kMaxScale), juce::roundToInt (kHeight * kMaxScale));
    setSize (kWidth, kHeight);
}

void PluginEditor::resized()
{
    faceplate.setTransform (juce::AffineTransform::scale (static_cast<float> (getWidth()) / kWidth));
}
