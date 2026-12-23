#include "VuMeter.h"

#include "Palette.h"

#include <juce_audio_basics/juce_audio_basics.h>

namespace
{
constexpr int kFramesPerSecond = 30;
constexpr float kNeedleSeconds = 0.065f;  // Settles in about 300 ms, like a VU meter.
constexpr float kRedrawThresholdDb = 0.02f;
constexpr float kTopDb = 3.0f;
constexpr float kMaxAngle = 0.82f;  // Radians either side of vertical.

struct Mark { float db; const char* label; };
constexpr Mark kMarks[] { { -20, "20" }, { -10, "10" }, { -7, "7" }, { -5, "5" }, { -3, "3" }, { -2, "2" },
                          { -1, "1" }, { 0, "0" }, { 1, "1" }, { 2, "2" }, { 3, "3" } };

// VU scales are linear in voltage, not in dB.
float angleFor (float db)
{
    const auto proportion = juce::jlimit (0.0f, 1.0f, juce::Decibels::decibelsToGain (db - kTopDb));
    return juce::jmap (proportion, -kMaxAngle, kMaxAngle);
}
}

VuMeter::VuMeter (const IGainReductionSource& sourceToShow) : source (sourceToShow)
{
    setTitle ("Gain reduction");
    setInterceptsMouseClicks (false, false);
    startTimerHz (kFramesPerSecond);
}

void VuMeter::timerCallback()
{
    const auto step = (1.0f - std::exp (-1.0f / (kNeedleSeconds * kFramesPerSecond))) * (source.getGainReductionDb() - shownDb);

    if (std::abs (step) > kRedrawThresholdDb)
    {
        shownDb += step;
        repaint();
    }
}

void VuMeter::paint (juce::Graphics& g)
{
    const auto frame = getLocalBounds().toFloat();
    const auto face = frame.reduced (9.0f);

    g.setGradientFill ({ palette::highlight, 0.0f, frame.getY(), palette::black, 0.0f, frame.getBottom(), false });
    g.fillRoundedRectangle (frame, 5.0f);
    g.setColour (juce::Colours::black);
    g.fillRoundedRectangle (face.expanded (2.0f), 3.0f);

    juce::Graphics::ScopedSaveState clip (g);
    g.reduceClipRegion (face.toNearestInt());

    // Lit from behind.
    g.setGradientFill ({ palette::meterCentre, face.getCentreX(), face.getCentreY(),
                         palette::meterEdge, face.getX(), face.getBottom(), true });
    g.fillRect (face);

    const juce::Point<float> pivot { face.getCentreX(), face.getBottom() + face.getHeight() * 0.14f };
    const auto radius = face.getHeight() * 0.82f;

    juce::Path scale, red;
    scale.addCentredArc (pivot.x, pivot.y, radius, radius, 0.0f, -kMaxAngle, angleFor (0.0f), true);
    red.addCentredArc (pivot.x, pivot.y, radius, radius, 0.0f, angleFor (0.0f), kMaxAngle, true);
    g.setColour (palette::meterInk);
    g.strokePath (scale, juce::PathStrokeType (1.5f));
    g.setColour (palette::meterRed);
    g.strokePath (red, juce::PathStrokeType (4.0f));

    g.setFont (palette::font (11.5f));
    for (const auto& mark : kMarks)
    {
        const auto a = angleFor (mark.db);
        g.setColour (mark.db > 0.0f ? palette::meterRed : palette::meterInk);
        g.drawLine ({ pivot.getPointOnCircumference (radius, a), pivot.getPointOnCircumference (radius + 7.0f, a) }, 1.4f);
        g.drawText (mark.label, juce::Rectangle<float> (24.0f, 14.0f).withCentre (pivot.getPointOnCircumference (radius + 15.0f, a)),
                    juce::Justification::centred, false);
    }

    g.setColour (palette::meterInk);
    g.setFont (palette::font (13.0f));
    g.drawText ("dB GAIN REDUCTION", face.withTrimmedTop (face.getHeight() * 0.56f).withHeight (16.0f), juce::Justification::centred, false);

    const auto needle = angleFor (-shownDb);
    const juce::Line<float> needleLine { pivot, pivot.getPointOnCircumference (radius + 4.0f, needle) };
    auto shadow = needleLine;
    shadow.applyTransform (juce::AffineTransform::translation (2.5f, 2.5f));
    g.setColour (juce::Colours::black.withAlpha (0.18f));
    g.drawLine (shadow, 2.0f);
    g.setColour (juce::Colours::black);
    g.drawLine (needleLine, 1.6f);

    g.setGradientFill ({ juce::Colours::white.withAlpha (0.16f), face.getX(), face.getY(),
                         juce::Colours::transparentWhite, face.getCentreX(), face.getBottom(), false });
    g.fillRect (face);
}
