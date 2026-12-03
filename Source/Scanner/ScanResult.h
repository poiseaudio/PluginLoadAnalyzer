#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace PluginScanPolicy
{
// A failed/empty shell scan must not erase descriptions from an earlier good scan.
inline bool mergeScanResult (juce::KnownPluginList& registry,
                             const juce::Array<juce::PluginDescription>& incoming,
                             const juce::String& format,
                             const juce::String& identifier)
{
    juce::Array<juce::PluginDescription> valid;
    for (const auto& description : incoming)
        if (description.pluginFormatName == format && description.name.isNotEmpty())
            valid.add (description);
    if (valid.isEmpty())
        return false;

    for (const auto& previous : registry.getTypes())
        if (previous.fileOrIdentifier == identifier && previous.pluginFormatName == format)
            registry.removeType (previous);
    for (const auto& description : valid)
        registry.addType (description);
    registry.removeFromBlacklist (identifier);
    return true;
}
}
