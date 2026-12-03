#pragma once
#include "PoiseTheme.h"
#include "ReferenceModel.h"
#include <cmath>
#include <array>

namespace LoadColours
{
inline juce::Colour band (ReferenceModel::LoadBand value)
{
    switch (value)
    {
        case ReferenceModel::LoadBand::featherweight: return PoiseTheme::loadGreen();
        case ReferenceModel::LoadBand::light: return PoiseTheme::greenYellow();
        case ReferenceModel::LoadBand::moderate: return PoiseTheme::yellow();
        case ReferenceModel::LoadBand::heavy: return PoiseTheme::orange();
        case ReferenceModel::LoadBand::extreme: return PoiseTheme::red();
    }
    return PoiseTheme::red();
}
inline double luminance (juce::Colour colour)
{
    const auto linear = [] (float c) { return c <= 0.04045f ? c / 12.92 : std::pow ((c + 0.055) / 1.055, 2.4); };
    return 0.2126 * linear (colour.getFloatRed()) + 0.7152 * linear (colour.getFloatGreen())
         + 0.0722 * linear (colour.getFloatBlue());
}
inline double contrast (juce::Colour a, juce::Colour b)
{
    const auto x = luminance (a), y = luminance (b);
    return (std::max (x, y) + 0.05) / (std::min (x, y) + 0.05);
}
// Bright fills stay vivid; text keeps its hue while gaining readable contrast.
inline juce::Colour ink (juce::Colour colour, juce::Colour surface = PoiseTheme::panel())
{
    for (int step = 0; step <= 20; ++step)
    {
        const auto candidate = colour.interpolatedWith (PoiseTheme::text(), static_cast<float> (step) / 20.0f);
        if (contrast (candidate, surface) >= 4.5) return candidate;
    }
    return PoiseTheme::text();
}
inline juce::Colour cpu (double value) { return band (ReferenceModel::loadBand (value)); }
inline juce::Colour text (ReferenceModel::LoadBand value)
{
    // The history can contain 600 points. Recompute contrast only on theme changes.
    static thread_local auto cachedMode = static_cast<PoiseTheme::Mode> (-1);
    static thread_local std::array<juce::Colour, 5> cache;
    const auto selected = PoiseTheme::mode();
    if (cachedMode != selected)
    {
        for (std::size_t index = 0; index < cache.size(); ++index)
            cache[index] = ink (band (static_cast<ReferenceModel::LoadBand> (index)));
        cachedMode = selected;
    }
    return cache[static_cast<std::size_t> (value)];
}
inline juce::Colour cpuText (double value) { return text (ReferenceModel::loadBand (value)); }
inline juce::Colour pressureText (double percent) { return text (ReferenceModel::pressureBand (percent)); }
}
