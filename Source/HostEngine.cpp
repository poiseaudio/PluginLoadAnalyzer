#include "HostEngine.h"

#include <cmath>
#include <fstream>

#if JUCE_MAC
 #include <mach/mach.h>
 #include <mach/mach_host.h>
#elif JUCE_WINDOWS
 #include <windows.h>
 #include <psapi.h>
#elif JUCE_LINUX
 #include <unistd.h>
#endif

namespace
{
juce::uint64 readResidentMemoryBytes() noexcept
{
   #if JUCE_MAC
    mach_task_basic_info_data_t info {};
    mach_msg_type_number_t count = MACH_TASK_BASIC_INFO_COUNT;
    const auto result = task_info (mach_task_self(),
                                   MACH_TASK_BASIC_INFO,
                                   reinterpret_cast<task_info_t> (&info),
                                   &count);
    return result == KERN_SUCCESS ? static_cast<juce::uint64> (info.resident_size) : 0;
   #elif JUCE_WINDOWS
    PROCESS_MEMORY_COUNTERS info {};
    info.cb = sizeof (info);
    return GetProcessMemoryInfo (GetCurrentProcess(), &info, sizeof (info))
             ? static_cast<juce::uint64> (info.WorkingSetSize) : 0;
   #elif JUCE_LINUX
    std::ifstream statm ("/proc/self/statm");
    juce::uint64 totalPages = 0, residentPages = 0;
    const auto pageSize = ::sysconf (_SC_PAGESIZE);
    return (statm >> totalPages >> residentPages) && pageSize > 0
             ? residentPages * static_cast<juce::uint64> (pageSize) : 0;
   #else
    return 0;
   #endif
}
}

HostEngine::HostEngine() = default;

HostEngine::~HostEngine()
{
    shutdown();
}

juce::String HostEngine::initialise()
{
    juce::AudioDeviceManager::AudioDeviceSetup preferred;
    preferred.sampleRate = AnalyzerDefaults::sampleRate;
    preferred.bufferSize = AnalyzerDefaults::bufferSize;
    const auto error = deviceManager.initialise (0, 2, nullptr, true, {}, &preferred);
    if (error.isNotEmpty())
        return error;
    deviceManager.addAudioCallback (this);
    captureMemoryBaseline();
    return {};
}

void HostEngine::shutdown()
{
    deviceManager.removeAudioCallback (this);
    unloadPlugin();
    deviceManager.closeAudioDevice();
}

void HostEngine::captureMemoryBaseline()
{
    memoryBaselineBytes.store (readResidentMemoryBytes());
}

void HostEngine::adoptPlugin (std::unique_ptr<juce::AudioPluginInstance> newPlugin)
{
    const juce::ScopedLock lock (pluginLock);
    if (plugin != nullptr)
    {
        plugin->suspendProcessing (true);
        plugin->releaseResources();
    }
    plugin = std::move (newPlugin);
    preparePluginLocked();
    resetStatistics();
}

void HostEngine::unloadPlugin()
{
    setMeasuring (false);
    const juce::ScopedLock lock (pluginLock);
    if (plugin != nullptr)
    {
        plugin->suspendProcessing (true);
        plugin->releaseResources();
        plugin.reset();
    }
    currentCpu.store (0.0);
    averageCpu.store (0.0);
    peakCpu.store (0.0);
    minimumCpu.store (0.0);
    memoryBaselineBytes.store (readResidentMemoryBytes());
}

juce::AudioPluginInstance* HostEngine::getPlugin() const noexcept
{
    return plugin.get();
}

void HostEngine::setMeasuring (bool shouldMeasure)
{
    const juce::ScopedLock lock (pluginLock);
    if (shouldMeasure)
    {
        resetStatistics();
        warmupBlocksRemaining = 24;
    }
    measuring.store (shouldMeasure && plugin != nullptr);
}

void HostEngine::resetStatistics()
{
    const juce::ScopedLock lock (pluginLock);
    statisticCount = 0;
    statisticSum = 0.0;
    statisticPeak = 0.0;
    statisticMinimum = 0.0;
    currentCpu.store (0.0);
    averageCpu.store (0.0);
    peakCpu.store (0.0);
    minimumCpu.store (0.0);
}

void HostEngine::setTestSignal (TestSignal signal) noexcept
{
    signalMode.store (static_cast<int> (signal));
}

void HostEngine::setMonitorAudio (bool shouldMonitor) noexcept
{
    monitorAudio.store (shouldMonitor);
}

juce::String HostEngine::applyAudioSetup (double sampleRate, int bufferSize)
{
    auto setup = deviceManager.getAudioDeviceSetup();
    setup.sampleRate = sampleRate;
    setup.bufferSize = bufferSize;
    const auto error = deviceManager.setAudioDeviceSetup (setup, true);
    if (error.isEmpty())
    {
        // Drivers may choose the nearest supported size. Report the actual setup.
        const auto actual = deviceManager.getAudioDeviceSetup();
        activeSampleRate.store (actual.sampleRate);
        activeBufferSize.store (actual.bufferSize);
        const juce::ScopedLock lock (pluginLock);
        preparePluginLocked();
        resetStatistics();
    }
    return error;
}

HostEngine::Snapshot HostEngine::getSnapshot() const
{
    Snapshot snapshot;
    snapshot.currentCpu = currentCpu.load();
    snapshot.averageCpu = averageCpu.load();
    snapshot.peakCpu = peakCpu.load();
    snapshot.minimumCpu = minimumCpu.load();
    snapshot.sampleRate = activeSampleRate.load();
    snapshot.bufferSize = activeBufferSize.load();
    snapshot.logicalCores = std::max (1, juce::SystemStats::getNumCpus());
    snapshot.measuring = measuring.load();
    const auto processBytes = readResidentMemoryBytes();
    snapshot.processMemoryMb = static_cast<double> (processBytes) / 1048576.0;
    const juce::ScopedLock lock (pluginLock);
    snapshot.loaded = plugin != nullptr;
    if (plugin != nullptr)
    {
        snapshot.pluginName = plugin->getName();
        const auto baseline = memoryBaselineBytes.load();
        const auto delta = processBytes > baseline ? processBytes - baseline : 0;
        snapshot.memoryDeltaMb = static_cast<double> (delta) / 1048576.0;
    }
    return snapshot;
}

juce::AudioDeviceManager& HostEngine::getDeviceManager() noexcept
{
    return deviceManager;
}

void HostEngine::preparePluginLocked()
{
    if (plugin == nullptr)
        return;
    const auto sampleRate = activeSampleRate.load();
    const auto bufferSize = activeBufferSize.load();
    plugin->enableAllBuses();
    const auto inputs = plugin->getTotalNumInputChannels();
    const auto outputs = plugin->getTotalNumOutputChannels();
    const auto channels = std::max (2, std::max (inputs, outputs));
    plugin->setPlayConfigDetails (inputs, outputs, sampleRate, bufferSize);
    plugin->setRateAndBufferSizeDetails (sampleRate, bufferSize);
    plugin->prepareToPlay (sampleRate, bufferSize);
    plugin->suspendProcessing (false);
    floatBuffer.setSize (channels, bufferSize, false, true, false);
    doubleBuffer.setSize (channels, bufferSize, false, true, false);
    midiBuffer.clear();
}

void HostEngine::generateTestSignal (int numSamples)
{
    const auto channels = floatBuffer.getNumChannels();
    const auto mode = static_cast<TestSignal> (signalMode.load());
    auto* first = floatBuffer.getWritePointer (0);
    const auto sampleRate = activeSampleRate.load();
    const auto phaseIncrement = juce::MathConstants<double>::twoPi * 1000.0 / sampleRate;

    for (int sample = 0; sample < numSamples; ++sample)
    {
        float value = 0.0f;
        if (mode == TestSignal::sine1kHz)
        {
            value = static_cast<float> (std::sin (phase) * 0.1);
            phase += phaseIncrement;
            if (phase >= juce::MathConstants<double>::twoPi)
                phase -= juce::MathConstants<double>::twoPi;
        }
        else if (mode == TestSignal::pinkNoise)
        {
            const auto white = static_cast<double> (random.nextFloat() * 2.0f - 1.0f);
            pinkState0 = 0.99765 * pinkState0 + white * 0.0990460;
            pinkState1 = 0.96300 * pinkState1 + white * 0.2965164;
            pinkState2 = 0.57000 * pinkState2 + white * 1.0526913;
            value = static_cast<float> ((pinkState0 + pinkState1 + pinkState2 + white * 0.1848) * 0.05);
        }
        first[sample] = value;
    }
    for (int channel = 1; channel < channels; ++channel)
        floatBuffer.copyFrom (channel, 0, floatBuffer, 0, 0, numSamples);
}

void HostEngine::publishSample (double cpuPercent) noexcept
{
    if (! std::isfinite (cpuPercent))
        return;
    ++statisticCount;
    statisticSum += cpuPercent;
    if (statisticCount == 1)
    {
        statisticPeak = cpuPercent;
        statisticMinimum = cpuPercent;
    }
    else
    {
        statisticPeak = std::max (statisticPeak, cpuPercent);
        statisticMinimum = std::min (statisticMinimum, cpuPercent);
    }
    currentCpu.store (cpuPercent);
    averageCpu.store (statisticSum / static_cast<double> (statisticCount));
    peakCpu.store (statisticPeak);
    minimumCpu.store (statisticMinimum);
}

void HostEngine::audioDeviceIOCallbackWithContext (const float* const*,
                                                   int,
                                                   float* const* outputChannelData,
                                                   int numOutputChannels,
                                                   int numSamples,
                                                   const juce::AudioIODeviceCallbackContext&)
{
    const juce::ScopedNoDenormals noDenormals;
    const juce::ScopedLock lock (pluginLock);
    if (plugin == nullptr)
    {
        for (int channel = 0; channel < numOutputChannels; ++channel)
            if (outputChannelData[channel] != nullptr)
                juce::FloatVectorOperations::clear (outputChannelData[channel], numSamples);
        return;
    }

    if (floatBuffer.getNumSamples() < numSamples)
    {
        floatBuffer.setSize (floatBuffer.getNumChannels(), numSamples, false, true, false);
        doubleBuffer.setSize (doubleBuffer.getNumChannels(), numSamples, false, true, false);
    }
    generateTestSignal (numSamples);
    midiBuffer.clear();

    const auto useDouble = plugin->isUsingDoublePrecision();
    if (useDouble)
        doubleBuffer.makeCopyOf (floatBuffer, true);

    const auto shouldMeasure = measuring.load() && warmupBlocksRemaining == 0;
    const auto start = shouldMeasure ? juce::Time::getMillisecondCounterHiRes() : 0.0;
    if (useDouble)
        plugin->processBlock (doubleBuffer, midiBuffer);
    else
        plugin->processBlock (floatBuffer, midiBuffer);
    if (shouldMeasure)
    {
        const auto elapsedMs = juce::Time::getMillisecondCounterHiRes() - start;
        const auto bufferWindowMs = static_cast<double> (numSamples) / activeSampleRate.load() * 1000.0;
        publishSample (bufferWindowMs > 0.0 ? elapsedMs / bufferWindowMs * 100.0 : 0.0);
    }
    else if (measuring.load() && warmupBlocksRemaining > 0)
    {
        --warmupBlocksRemaining;
    }

    if (useDouble)
        floatBuffer.makeCopyOf (doubleBuffer, true);
    for (int channel = 0; channel < numOutputChannels; ++channel)
    {
        if (outputChannelData[channel] == nullptr)
            continue;
        if (monitorAudio.load() && channel < floatBuffer.getNumChannels())
            juce::FloatVectorOperations::copy (outputChannelData[channel], floatBuffer.getReadPointer (channel), numSamples);
        else
            juce::FloatVectorOperations::clear (outputChannelData[channel], numSamples);
    }
}

void HostEngine::audioDeviceAboutToStart (juce::AudioIODevice* device)
{
    if (device != nullptr)
    {
        activeSampleRate.store (device->getCurrentSampleRate());
        activeBufferSize.store (device->getCurrentBufferSizeSamples());
    }
    const juce::ScopedLock lock (pluginLock);
    preparePluginLocked();
    resetStatistics();
}

void HostEngine::audioDeviceStopped()
{
    measuring.store (false);
}
