#include "../Source/AnalyzerDefaults.h"
#include "../Source/PluginSearch.h"
#include "../Source/Scanner/ScanPolicy.h"
#include <iostream>

int main()
{
    int failures = 0;
    const auto check = [&failures] (bool condition, const char* name)
    {
        if (! condition) { std::cerr << "FAIL " << name << '\n'; ++failures; }
    };
    juce::PluginDescription ssl;
    ssl.name = "SSL 4000 E";
    ssl.descriptiveName = "SSL 4000 E Channel Strip";
    ssl.manufacturerName = "Universal Audio";
    ssl.pluginFormatName = "VST3";
    ssl.category = "Fx|EQ";
    ssl.fileOrIdentifier = "/plugins/SSL 4000 E.vst3";
    ssl.uniqueId = 17;
    check (matchesPluginSearch (ssl, ""), "empty search");
    check (matchesPluginSearch (ssl, "  \t  "), "whitespace search");
    check (matchesPluginSearch (ssl, "ssl"), "case-insensitive name");
    check (matchesPluginSearch (ssl, "uNIVERsal"), "manufacturer");
    check (matchesPluginSearch (ssl, "SSL vst3 audio"), "terms across fields");
    check (matchesPluginSearch (ssl, "eq"), "category");
    check (matchesPluginSearch (ssl, "\"channel strip\""), "quoted phrase");
    check (! matchesPluginSearch (ssl, "ssl missing"), "all terms required");
    check (! matchesPluginSearch (ssl, "AudioUnit"), "format excludes wrong entry");
    auto au = ssl;
    au.pluginFormatName = "AudioUnit";
    check (pluginSearchIdentity (ssl) != pluginSearchIdentity (au), "AU and VST3 identity");
    auto other = ssl;
    other.uniqueId = 18;
    check (pluginSearchIdentity (ssl) != pluginSearchIdentity (other), "same-name shell identities");
    check (matchesPluginSearch (ssl, "ssl\nvst3"), "multiline pasted query");
    auto unicode = ssl;
    unicode.name = juce::String::fromUTF8 ("Écho 日本語");
    check (matchesPluginSearch (unicode, juce::String::fromUTF8 ("écho 日本")), "Unicode names");
    check (AnalyzerDefaults::bufferSize == 512, "512 sample default");
    check (AnalyzerDefaults::sampleRate == 48000.0, "48 kHz default preserved");

    const juce::String macShell = "/Library/Audio/Plug-Ins/VST3/WaveShell1-VST3 17.0.vst3";
    const juce::String winShell = "C:\\Program Files\\Common Files\\VST3\\waveshell1-vst3 17.0.VST3";
    check (PluginScanPolicy::isWaveShell (macShell), "macOS WaveShell bundle recognition");
    check (PluginScanPolicy::isWaveShell (winShell), "Windows WaveShell path recognition");
    check (! PluginScanPolicy::isWaveShell ("/WaveShells V17/Other.vst3"), "parent name alone is not a WaveShell");
    check (! PluginScanPolicy::isWaveShell ("/plugins/WaveShell-AU.component"), "AU is not a VST3 WaveShell");
    check (PluginScanPolicy::timeoutMs (macShell) >= 300000.0,
           "large shells receive at least five minutes for enumeration");
    check (PluginScanPolicy::timeoutMs (ssl.fileOrIdentifier) < PluginScanPolicy::timeoutMs (macShell),
           "ordinary plugins retain a shorter timeout");
    check (PluginScanPolicy::needsWaveShellFallback ({ ssl.fileOrIdentifier }), "no normal shell uses fallback");
    check (! PluginScanPolicy::needsWaveShellFallback ({ ssl.fileOrIdentifier, macShell }),
           "normal WaveShell prevents duplicate backup discovery");
    const auto fixture = juce::File::getSpecialLocation (juce::File::tempDirectory)
                             .getNonexistentChildFile ("PoiseScanPolicyTests", "", false);
    const auto cleanup = juce::ScopeGuard ([fixture] { fixture.deleteRecursively(); });
    const auto backup17 = fixture.getChildFile ("WaveShells V17");
    const auto backup16 = fixture.getChildFile ("WaveShells V16");
    check (backup17.createDirectory().wasOk() && backup16.createDirectory().wasOk(), "backup fixtures created");
    check (fixture.getChildFile ("Plug-Ins V17").createDirectory().wasOk(), "raw plugin folder fixture created");
    const auto folders = PluginScanPolicy::backupShellFolders ({ fixture, fixture, fixture.getChildFile ("Missing") });
    check (folders.getNumPaths() == 2, "backup discovery excludes raw plugins, missing roots and duplicates");
    check (folders[0] == backup17 || folders[1] == backup17, "versioned shell backup found");
    if (failures == 0) std::cout << "All analyzer behavior tests passed.\n";
    return failures == 0 ? 0 : 1;
}
