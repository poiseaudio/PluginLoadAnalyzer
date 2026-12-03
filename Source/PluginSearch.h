#pragma once

#include <juce_audio_processors_headless/juce_audio_processors_headless.h>
#include <limits>
#include <locale>

inline juce::String foldPluginSearchText (const juce::String& text)
{
    // Use the user's character locale without changing a hosted plugin's global locale.
    static const auto searchLocale = []
    {
        try { return std::locale (""); }
        catch (...) { return std::locale::classic(); }
    }();
    const auto& characters = std::use_facet<std::ctype<wchar_t>> (searchLocale);
    juce::String folded;
    folded.preallocateBytes (text.getNumBytesAsUTF8());
    for (auto character : text)
        folded += character <= static_cast<juce::juce_wchar> (std::numeric_limits<wchar_t>::max())
            ? static_cast<juce::juce_wchar> (characters.tolower (static_cast<wchar_t> (character)))
            : character;
    return folded;
}

// Every search term may match a different field, e.g. "ssl vst3".
inline bool matchesPluginSearch (const juce::PluginDescription& plugin, const juce::String& query)
{
    auto terms = juce::StringArray::fromTokens (query.trim(), " \t\r\n", "\"");
    terms.removeEmptyStrings();
    const auto searchable = foldPluginSearchText (plugin.name + " " + plugin.descriptiveName + " "
                          + plugin.manufacturerName + " " + plugin.pluginFormatName + " " + plugin.category);
    for (const auto& term : terms)
        if (! searchable.contains (foldPluginSearchText (term.unquoted())))
            return false;
    return true;
}

inline juce::String pluginSearchIdentity (const juce::PluginDescription& plugin)
{
    return plugin.pluginFormatName + ":" + plugin.createIdentifierString();
}
