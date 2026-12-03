#pragma once

#include <JuceHeader.h>

// Scanner-only support paths. No other DCC-I module or runtime state is used.
namespace DCCIFiles
{
inline juce::File supportDirectory()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
       #if JUCE_MAC
        .getChildFile ("Application Support")
       #endif
        .getChildFile ("Poise Audio/Plugin Load Analyzer");
}

inline juce::File legacySupportDirectory()
{
    return supportDirectory();
}

inline juce::File pluginRegistry()
{
    return supportDirectory().getChildFile ("known-plugins.xml");
}

inline juce::File deadMansPedal()
{
    return supportDirectory().getChildFile ("scan-dead-mans-pedal.txt");
}

inline juce::File scanWorker()
{
    return juce::File::getSpecialLocation (juce::File::currentExecutableFile)
       #if JUCE_WINDOWS
        .getSiblingFile ("PoiseScanWorker.exe");
       #else
        .getSiblingFile ("PoiseScanWorker");
       #endif
}

inline juce::File scanReport()
{
    return supportDirectory().getChildFile ("scan-report.txt");
}
}
