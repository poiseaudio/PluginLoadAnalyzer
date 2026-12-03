#pragma once

#include <JuceHeader.h>

namespace PoiseBranding
{
// Reused from DCC-I 2.0.2, Source/PluginEditor.cpp. Keep this geometry exact.
inline void drawMark (juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour colour)
{
    const juce::Graphics::ScopedSaveState saved (g);
    const auto scale = std::min (bounds.getWidth() / 53.0f, bounds.getHeight() / 24.0f);
    g.addTransform (juce::AffineTransform::scale (scale)
        .translated (bounds.getX() - 32.0f * scale, bounds.getY() - 27.0f * scale));
    g.setColour (colour);
    g.fillRect (32, 28, 45, 3);
    g.fillRect (82, 28, 3, 3);
    juce::Path wave;
    wave.startNewSubPath (33, 44);
    wave.cubicTo (49, 30, 63, 57, 84, 44);
    g.strokePath (wave, juce::PathStrokeType (2.8f));
}
}
