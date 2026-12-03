#include "PluginScanner.h"
#include "PluginRegistry.h"
#include "PluginCacheLock.h"
#include "ScanPolicy.h"
#include "ScanResult.h"

#include <vector>

PluginScanner::PluginScanner (juce::AudioPluginFormatManager& fm)
    : juce::Thread ("Poise Plugin Scanner"),
      formatManager (fm)
{
}

PluginScanner::~PluginScanner()
{
    stop();
}

void PluginScanner::start (bool retryFailed)
{
    if (isThreadRunning())
        return;

    progress.store (0.0f);
    retryFailedOnNextRun.store (retryFailed);
    scanning.store (true);
    setStatus ("Finding plugins...");
    if (! startThread (juce::Thread::Priority::low))
    {
        scanning.store (false);
        setStatus ("Scan failed - scanner could not start");
        if (onFinished) juce::MessageManager::callAsync (onFinished);
    }
}

void PluginScanner::stop()
{
    signalThreadShouldExit();
    stopThread (5000);
    scanning.store (false);
}

juce::String PluginScanner::getStatus() const
{
    const juce::ScopedLock lock (statusLock);
    return status;
}

void PluginScanner::setStatus (juce::String s)
{
    const juce::ScopedLock lock (statusLock);
    status = std::move (s);
}

void PluginScanner::run()
{
    // The worker owns discovery; the DAW only handles XML descriptions. Always
    // notify on early failures too, without sharing a mutable list across threads.
    const auto finished = onFinished;
    const auto complete = juce::ScopeGuard ([this, finished]
    {
        scanning.store (false);
        if (finished)
            juce::MessageManager::callAsync (finished);
    });
    PluginCacheLock cacheLock;
    if (! cacheLock.locked())
    {
        setStatus ("Scan unavailable - another scan is running or the cache is not writable");
        return;
    }
    juce::KnownPluginList knownPlugins;
    auto previous = juce::parseXML (DCCIFiles::pluginRegistry());
    if (previous == nullptr)
        previous = juce::parseXML (DCCIFiles::legacySupportDirectory().getChildFile ("known-plugins.xml"));
    if (previous != nullptr)
        knownPlugins.recreateFromXml (*previous);
    DCCIFiles::supportDirectory().createDirectory();
    const auto registryFile = DCCIFiles::pluginRegistry();
    const auto pedal = DCCIFiles::deadMansPedal();
    const auto legacyPedal = DCCIFiles::legacySupportDirectory()
                                 .getChildFile ("scan-dead-mans-pedal.txt");
    const auto report = DCCIFiles::scanReport();
    const auto worker = DCCIFiles::scanWorker();
    const auto temporaryDirectory = DCCIFiles::supportDirectory().getChildFile ("ScanTemp");
    temporaryDirectory.deleteRecursively();
    if (! temporaryDirectory.createDirectory())
    {
        setStatus ("Scan failed - cache folder is not writable");
        return;
    }
    const auto cleanTemporary = juce::ScopeGuard ([temporaryDirectory] { temporaryDirectory.deleteRecursively(); });

    if (! worker.existsAsFile())
    {
        setStatus ("Scanner helper missing - reinstall Plugin Load Analyzer");
        return;
    }

    const auto saveResults = [&knownPlugins, registryFile]
    {
        if (auto xml = knownPlugins.createXml())
            return registryFile.replaceWithText (xml->toString());
        return false;
    };

    const bool fullRescan = retryFailedOnNextRun.exchange (false);
    if (fullRescan)
    {
        knownPlugins.clearBlacklistedFiles();
        pedal.deleteFile();
        if (legacyPedal != pedal)
            legacyPedal.deleteFile();
        saveResults();
    }
    else
    {
        // Import the interrupted file recorded by older, in-process builds.
        for (const auto& id : juce::StringArray::fromLines (pedal.loadFileAsString()))
            if (id.isNotEmpty())
                knownPlugins.addToBlacklist (id);
        if (legacyPedal != pedal)
            for (const auto& id : juce::StringArray::fromLines (legacyPedal.loadFileAsString()))
                if (id.isNotEmpty())
                    knownPlugins.addToBlacklist (id);

        if (saveResults())
        {
            pedal.deleteFile();
            if (legacyPedal != pedal)
                legacyPedal.deleteFile();
        }
    }

    struct WorkerExit
    {
        bool started = false;
        bool finished = false;
        juce::uint32 code = 0;
    };

    const auto invokeWorker = [this, &worker] (const juce::StringArray& arguments, double timeoutMs)
    {
        juce::StringArray command { worker.getFullPathName() };
        command.addArray (arguments);
        juce::ChildProcess process;
        WorkerExit result;
        result.started = process.start (command, 0);
        if (! result.started)
            return result;

        const double deadline = juce::Time::getMillisecondCounterHiRes() + timeoutMs;
        while (! threadShouldExit() && juce::Time::getMillisecondCounterHiRes() < deadline)
            if (process.waitForProcessToFinish (20))
            {
                result.finished = true;
                result.code = process.getExitCode();
                break;
            }

        if (! result.finished)
        {
            process.kill();
            process.waitForProcessToFinish (1000);
        }
        return result;
    };

    struct Candidate
    {
        juce::AudioPluginFormat* format;
        juce::String identifier;
    };

    // Distinguish a missing/blocked/incompatible helper from a bad plugin.
    // No plugin may be blacklisted until the helper itself has launched.
    const auto selfTest = invokeWorker ({ "--self-test" }, 10000.0);
    if (! selfTest.started || ! selfTest.finished || selfTest.code != 0)
    {
        setStatus (threadShouldExit() ? "Scan stopped" : "Scanner helper failed - reinstall Plugin Load Analyzer");
        return;
    }

    std::vector<Candidate> candidates;
    juce::StringArray reportLines;
    int formatErrors = 0;
    bool scannerBroken = false;
    for (auto* format : formatManager.getFormats())
    {
        if (threadShouldExit())
            break;
        if (format == nullptr || ! format->canScanForPlugins())
            continue;

        setStatus ("Finding " + format->getName() + " plugins...");
        const auto output = temporaryDirectory.getNonexistentChildFile ("list", ".xml");
        const auto result = invokeWorker ({ "--list", format->getName(), output.getFullPathName() }, 120000.0);
        if (threadShouldExit())
        {
            output.deleteFile();
            break;
        }

        if (! result.started)
        {
            scannerBroken = true;
            setStatus ("Scanner helper could not launch - rebuild Plugin Load Analyzer");
            output.deleteFile();
            break;
        }

        bool listed = false;
        if (result.finished && result.code == 0)
            if (auto xml = juce::parseXML (output))
                if (xml->hasTagName ("DCCI_LIST"))
                {
                    for (const auto* item : xml->getChildIterator())
                        if (item->hasTagName ("ITEM"))
                        {
                            const auto id = item->getStringAttribute ("id");
                            if (id.isNotEmpty())
                                candidates.push_back ({ format, id });
                        }
                    listed = true;
                }
        output.deleteFile();

        if (! listed)
        {
            ++formatErrors;
            reportLines.add ("Could not enumerate " + format->getName() + " plugins");
            report.replaceWithText (reportLines.joinIntoString ("\n"));
        }
    }

    int completed = 0;
    for (const auto& candidate : candidates)
    {
        if (threadShouldExit() || scannerBroken)
            break;

        auto* format = candidate.format;
        const auto& id = candidate.identifier;
        const auto shortName = id.fromLastOccurrenceOf ("/", false, false);
        const auto advance = [this, &completed, total = candidates.size()]
        {
            progress.store (static_cast<float> (++completed) / static_cast<float> (total));
        };

        if (id.endsWithIgnoreCase ("DCC-I.vst3")
            || id.endsWithIgnoreCase ("DCC-I.component")
            || id.endsWithIgnoreCase ("DCCI.vst3")
            || id.endsWithIgnoreCase ("DCCI.component")
            || knownPlugins.getBlacklistedFiles().contains (id)
            || (! fullRescan && knownPlugins.getTypeForFile (id) != nullptr))
        {
            advance();
            continue;
        }

        setStatus ("Scanning " + shortName + " (" + juce::String (completed + 1)
                   + "/" + juce::String (static_cast<int> (candidates.size())) + ")");
        if (PluginScanPolicy::isWaveShell (id))
            setStatus (getStatus() + " - large Waves bundles can take a few minutes");

        const auto output = temporaryDirectory.getNonexistentChildFile ("scan", ".xml");
        const auto result = invokeWorker ({ "--scan", format->getName(), id,
                                            output.getFullPathName() }, PluginScanPolicy::timeoutMs (id));

        if (threadShouldExit())
        {
            output.deleteFile();
            break;
        }

        bool validResult = false;
        juce::String diagnostic;
        if (result.started && result.finished && result.code == 0)
            if (auto xml = juce::parseXML (output))
                if (xml->hasTagName ("DCCI_SCAN"))
                {
                    juce::Array<juce::PluginDescription> scanned;
                    for (const auto* child : xml->getChildIterator())
                    {
                        juce::PluginDescription description;
                        if (description.loadFromXml (*child))
                            scanned.add (description);
                    }
                    validResult = PluginScanPolicy::mergeScanResult (knownPlugins, scanned, format->getName(), id);
                    diagnostic = xml->getStringAttribute ("diagnostic");
                }

        output.deleteFile();

        // A broken helper must not blacklist every installed plugin.
        if (! result.started
            || (result.finished && (result.code == 2 || result.code == 3 || result.code == 4)))
        {
            scannerBroken = true;
            setStatus ("Scanner helper failed - rebuild Plugin Load Analyzer");
            reportLines.add ("Scanner helper error while checking " + format->getName() + ": " + id);
            report.replaceWithText (reportLines.joinIntoString ("\n"));
            break;
        }

        if (! validResult)
        {
            const juce::String reason = ! result.finished ? "timed out"
                                        : result.code == 0 ? "returned no results"
                                                           : "scanner crashed";
            reportLines.add (format->getName() + ": " + id + " - " + reason
                             + (diagnostic.isNotEmpty() ? " (" + diagnostic + ")" : juce::String()));
            report.replaceWithText (reportLines.joinIntoString ("\n"));
            knownPlugins.addToBlacklist (id);
            setStatus ("Skipped " + shortName + " (" + reason + ")");
            // A broken third-party plugin is already isolated in its own process.
            // Continue discovering later plugins, including any WaveShells.
        }

        saveResults();
        advance();
    }

    if (reportLines.isEmpty())
        report.replaceWithText ("No plugin scan failures.\n");

    saveResults();
    if (! scannerBroken && ! threadShouldExit())
        progress.store (1.0f);
    if (threadShouldExit())
        setStatus ("Scan stopped");
    else if (! scannerBroken)
    {
        juce::String finalStatus = "Scan complete - "
                                   + juce::String (knownPlugins.getBlacklistedFiles().size()) + " skipped";
        if (formatErrors > 0)
            finalStatus += " - " + juce::String (formatErrors) + " format errors";
        setStatus (finalStatus);
    }
}
