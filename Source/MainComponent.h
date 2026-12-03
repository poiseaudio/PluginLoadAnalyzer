#pragma once

#include <JuceHeader.h>
#include "ComputerToleranceComponent.h"
#include "DashboardComponent.h"
#include "HostEngine.h"
#include "Scanner/PluginScanner.h"
#include <atomic>
#include <memory>

class AnalyzerLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    AnalyzerLookAndFeel();
    void refreshPalette();
};

class MainComponent final : public juce::Component,
                            private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    bool reloadPluginRegistry();
    void refreshPluginList();
    void syncAudioControls();
    void loadDescription (const juce::PluginDescription& description);
    void choosePluginFile();
    void scanPluginFile (const juce::File& file);
    void importFinished (const juce::Array<juce::PluginDescription>& descriptions, const juce::String& error);
    void openPluginEditor();
    void closePluginEditor();
    void unloadPlugin();
    void applyAudioSetup();
    void savePluginRegistry();

    class EditorWindow final : public juce::DocumentWindow
    {
    public:
        explicit EditorWindow (std::function<void()> onCloseRequested);
        void closeButtonPressed() override;
        int getDesktopWindowStyleFlags() const override;
    private:
        std::function<void()> onClose;
    };

    AnalyzerLookAndFeel lookAndFeel;
    HostEngine engine;
    juce::AudioPluginFormatManager formatManager;
    juce::KnownPluginList knownPlugins;
    PluginScanner scanner;
    DashboardComponent dashboard;
    ComputerToleranceComponent computerTolerance;
    juce::TabbedComponent analysisTabs { juce::TabbedButtonBar::TabsAtTop };

   #if JUCE_MAC
    juce::TextButton loadFileButton { "Load VST3 / AU File" };
   #else
    juce::TextButton loadFileButton { "Load VST3 File" };
   #endif
    juce::TextButton scanButton { "Scan Plugins" };
    juce::TextButton rescanButton { "Rescan" };
    juce::TextButton editorButton { "Open Plugin Editor" };
    juce::TextButton unloadButton { "Unload" };
    juce::TextButton measureButton { "Start Measurement" };
    juce::TextButton resetButton { "Reset Statistics" };
    juce::ComboBox pluginList;
    juce::ComboBox appearanceBox;
    juce::TextEditor pluginSearch;
    juce::ComboBox sampleRateBox;
    juce::ComboBox bufferSizeBox;
    juce::ComboBox signalBox;
    juce::Slider baselineSlider;
    juce::ToggleButton monitorToggle { "Monitor processed audio" };
    juce::Label statusLabel;
    double scanProgressValue = 0.0;
    juce::ProgressBar scanProgress;

    juce::Array<juce::PluginDescription> descriptions;
    std::unique_ptr<juce::FileChooser> fileChooser;
    std::unique_ptr<EditorWindow> editorWindow;
   #if JUCE_MAC
    juce::String operationStatus { "Select a VST3 or AU plugin to begin." };
   #else
    juce::String operationStatus { "Select a VST3 plugin to begin." };
   #endif
    juce::String selectedPluginIdentity;
    juce::uint64 pluginLoadGeneration = 0;
    std::atomic<bool> importRunning { false };
    bool refreshingPluginList = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
