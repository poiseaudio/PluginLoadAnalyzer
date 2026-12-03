#include <JuceHeader.h>
#include "MainComponent.h"
#include "PoiseTheme.h"

class PluginLoadAnalyzerApplication final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "Poise Audio - Plugin Load Analyzer"; }
    const juce::String getApplicationVersion() override { return ProjectInfo::versionString; }
    bool moreThanOneInstanceAllowed() override { return false; }

    void initialise (const juce::String&) override
    {
        mainWindow = std::make_unique<MainWindow> (getApplicationName());
    }

    void shutdown() override
    {
        mainWindow.reset();
    }

    void systemRequestedQuit() override
    {
        quit();
    }

    void anotherInstanceStarted (const juce::String&) override {}

private:
    class MainWindow final : public juce::DocumentWindow
    {
    public:
        explicit MainWindow (const juce::String& name)
            : juce::DocumentWindow (name, PoiseTheme::background(), juce::DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar (true);
            setContentOwned (new MainComponent(), true);
            setResizable (true, true);
            setResizeLimits (1120, 860, 2400, 1600);
            centreWithSize (1280, 860);
            setVisible (true);
        }

        void closeButtonPressed() override
        {
            if (auto* application = juce::JUCEApplication::getInstance())
                application->systemRequestedQuit();
        }

    private:
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainWindow)
    };

    std::unique_ptr<MainWindow> mainWindow;
};

START_JUCE_APPLICATION (PluginLoadAnalyzerApplication)
