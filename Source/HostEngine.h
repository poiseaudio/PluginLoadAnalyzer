#pragma once

#include <JuceHeader.h>
#include "AnalyzerDefaults.h"
#include <atomic>
#include <memory>

class HostEngine final : private juce::AudioIODeviceCallback
{
public:
    enum class TestSignal { sine1kHz, pinkNoise, silence };

    struct Snapshot
    {
        double currentCpu = 0.0;
        double averageCpu = 0.0;
        double peakCpu = 0.0;
        double minimumCpu = 0.0;
        double memoryDeltaMb = 0.0;
        double processMemoryMb = 0.0;
        double sampleRate = AnalyzerDefaults::sampleRate;
        int bufferSize = AnalyzerDefaults::bufferSize;
        int logicalCores = 1;
        bool loaded = false;
        bool measuring = false;
        juce::String pluginName;
    };

    HostEngine();
    ~HostEngine() override;

    juce::String initialise();
    void shutdown();

    void captureMemoryBaseline();
    void adoptPlugin (std::unique_ptr<juce::AudioPluginInstance> newPlugin);
    void unloadPlugin();
    juce::AudioPluginInstance* getPlugin() const noexcept;

    void setMeasuring (bool shouldMeasure);
    void resetStatistics();
    void setTestSignal (TestSignal signal) noexcept;
    void setMonitorAudio (bool shouldMonitor) noexcept;
    juce::String applyAudioSetup (double sampleRate, int bufferSize);

    Snapshot getSnapshot() const;
    juce::AudioDeviceManager& getDeviceManager() noexcept;

private:
    void audioDeviceIOCallbackWithContext (const float* const* inputChannelData,
                                           int numInputChannels,
                                           float* const* outputChannelData,
                                           int numOutputChannels,
                                           int numSamples,
                                           const juce::AudioIODeviceCallbackContext& context) override;
    void audioDeviceAboutToStart (juce::AudioIODevice* device) override;
    void audioDeviceStopped() override;

    void preparePluginLocked();
    void generateTestSignal (int numSamples);
    void publishSample (double cpuPercent) noexcept;

    juce::AudioDeviceManager deviceManager;
    mutable juce::CriticalSection pluginLock;
    std::unique_ptr<juce::AudioPluginInstance> plugin;
    juce::AudioBuffer<float> floatBuffer;
    juce::AudioBuffer<double> doubleBuffer;
    juce::MidiBuffer midiBuffer;

    std::atomic<bool> measuring { false };
    std::atomic<bool> monitorAudio { false };
    std::atomic<int> signalMode { static_cast<int> (TestSignal::pinkNoise) };
    std::atomic<double> currentCpu { 0.0 };
    std::atomic<double> averageCpu { 0.0 };
    std::atomic<double> peakCpu { 0.0 };
    std::atomic<double> minimumCpu { 0.0 };
    std::atomic<double> activeSampleRate { AnalyzerDefaults::sampleRate };
    std::atomic<int> activeBufferSize { AnalyzerDefaults::bufferSize };
    std::atomic<juce::uint64> memoryBaselineBytes { 0 };

    double phase = 0.0;
    double pinkState0 = 0.0;
    double pinkState1 = 0.0;
    double pinkState2 = 0.0;
    juce::Random random;
    juce::uint64 statisticCount = 0;
    double statisticSum = 0.0;
    double statisticPeak = 0.0;
    double statisticMinimum = 0.0;
    int warmupBlocksRemaining = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HostEngine)
};
