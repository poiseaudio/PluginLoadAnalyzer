#include "MainComponent.h"
#include "Branding.h"
#include "PoiseTheme.h"
#include "PluginSearch.h"
#include "Scanner/PluginCacheLock.h"
#include "Scanner/PluginRegistry.h"
#include "Scanner/ScanPolicy.h"

#include <thread>

AnalyzerLookAndFeel::AnalyzerLookAndFeel()
{
    setDefaultSansSerifTypefaceName (PoiseTheme::fontFamily());
    refreshPalette();
}

void AnalyzerLookAndFeel::refreshPalette()
{
    const auto background = PoiseTheme::background();
    const auto panel = PoiseTheme::surface();
    const auto outline = PoiseTheme::border();
    const auto text = PoiseTheme::text();
    const auto cyan = PoiseTheme::accent();
    setColour (juce::ResizableWindow::backgroundColourId, background);
    setColour (juce::DocumentWindow::textColourId, text);
    setColour (juce::TextButton::buttonColourId, panel);
    setColour (juce::TextButton::buttonOnColourId, cyan.withAlpha (0.22f));
    setColour (juce::TextButton::textColourOffId, text);
    setColour (juce::TextButton::textColourOnId, cyan);
    setColour (juce::ComboBox::backgroundColourId, panel);
    setColour (juce::ComboBox::outlineColourId, outline);
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::arrowColourId, text);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, cyan.withAlpha (0.22f));
    setColour (juce::PopupMenu::highlightedTextColourId, text);
    setColour (juce::Label::textColourId, text);
    setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxTextColourId, text);
    setColour (juce::Slider::textBoxBackgroundColourId, panel);
    setColour (juce::Slider::textBoxOutlineColourId, outline);
    setColour (juce::Slider::trackColourId, cyan);
    setColour (juce::Slider::thumbColourId, cyan);
    setColour (juce::ProgressBar::backgroundColourId, panel);
    setColour (juce::ProgressBar::foregroundColourId, cyan);
    setColour (juce::ToggleButton::textColourId, text);
    setColour (juce::ToggleButton::tickColourId, cyan);
    setColour (juce::ToggleButton::tickDisabledColourId, PoiseTheme::border());
    setColour (juce::CaretComponent::caretColourId, cyan);
    setColour (juce::TextEditor::backgroundColourId, panel);
    setColour (juce::TextEditor::textColourId, text);
    setColour (juce::TextEditor::outlineColourId, outline);
    setColour (juce::TextEditor::focusedOutlineColourId, cyan);
    setColour (juce::TextEditor::highlightColourId, PoiseTheme::selection());
    setColour (juce::TextEditor::highlightedTextColourId, text);
    setColour (juce::TabbedButtonBar::tabTextColourId, text);
    setColour (juce::TabbedButtonBar::frontTextColourId, text);
    setColour (juce::TabbedButtonBar::tabOutlineColourId, outline);
    setColour (juce::TabbedButtonBar::frontOutlineColourId, outline);
    setColour (juce::TabbedComponent::backgroundColourId, background);
    setColour (juce::TabbedComponent::outlineColourId, outline);
    setColour (juce::ScrollBar::thumbColourId, PoiseTheme::scrollThumb());
}

MainComponent::EditorWindow::EditorWindow (std::function<void()> onCloseRequested)
    : juce::DocumentWindow ("Plugin Editor", PoiseTheme::panel(), juce::DocumentWindow::closeButton, false),
      onClose (std::move (onCloseRequested))
{
    setSize (400, 300);
    setUsingNativeTitleBar (true);
    setDropShadowEnabled (true);
    // Create the peer after construction so the host's drawing-style override
    // is used from the very first native window (including Cocoa AU views).
    addToDesktop (getDesktopWindowStyleFlags());
}

int MainComponent::EditorWindow::getDesktopWindowStyleFlags() const
{
    // Some hosted native views, including Waves, cannot draw correctly through
    // JUCE's asynchronous CoreGraphics path. Other platforms ignore this flag.
    return juce::DocumentWindow::getDesktopWindowStyleFlags()
         | juce::ComponentPeer::windowRequiresSynchronousCoreGraphicsRendering;
}

void MainComponent::EditorWindow::closeButtonPressed()
{
    if (onClose)
        onClose();
}

MainComponent::MainComponent()
    : scanner (formatManager),
      scanProgress (scanProgressValue)
{
    setLookAndFeel (&lookAndFeel);
    setOpaque (true);
    appearanceBox.addItem ("Bright", 1);
    appearanceBox.addItem ("Dark", 2);
    appearanceBox.addItem ("Gold", 3);
    appearanceBox.setName ("Appearance");
    appearanceBox.setSelectedId (1, juce::dontSendNotification);
    appearanceBox.onChange = [this]
    {
        const auto id = appearanceBox.getSelectedId();
        PoiseTheme::setMode (id == 1 ? PoiseTheme::Mode::bright
                             : id == 2 ? PoiseTheme::Mode::dark : PoiseTheme::Mode::gold);
        lookAndFeel.refreshPalette();
        statusLabel.setColour (juce::Label::textColourId, PoiseTheme::secondary());
        pluginSearch.setTextToShowWhenEmpty ("Search name, maker or format...", PoiseTheme::secondary());
        analysisTabs.setTabBackgroundColour (0, PoiseTheme::background());
        analysisTabs.setTabBackgroundColour (1, PoiseTheme::background());
        sendLookAndFeelChange();
        repaint();
    };
    addAndMakeVisible (appearanceBox);

   #if JUCE_PLUGINHOST_VST3
    formatManager.addFormat (std::make_unique<juce::VST3PluginFormat>());
   #endif
   #if JUCE_MAC && JUCE_PLUGINHOST_AU
    formatManager.addFormat (std::make_unique<juce::AudioUnitPluginFormat>());
   #endif

    scanner.onFinished = [safe = juce::Component::SafePointer<MainComponent> (this)]
    {
        if (auto* self = safe.getComponent())
        {
            const auto registryLoaded = self->reloadPluginRegistry();
            self->refreshPluginList();
            self->operationStatus = self->scanner.getStatus();
            self->operationStatus += registryLoaded
                ? " - " + juce::String (self->descriptions.size()) + " plugins listed"
                : " - registry reload failed";
        }
    };

    reloadPluginRegistry();

    analysisTabs.setTabBarDepth (34);
    analysisTabs.addTab ("LIVE ANALYSIS", PoiseTheme::background(), &dashboard, false);
    analysisTabs.addTab ("COMPUTER TOLERANCE", PoiseTheme::background(), &computerTolerance, false);
    addAndMakeVisible (analysisTabs);
    addAndMakeVisible (loadFileButton);
    addAndMakeVisible (scanButton);
    addAndMakeVisible (rescanButton);
    addAndMakeVisible (editorButton);
    addAndMakeVisible (unloadButton);
    addAndMakeVisible (measureButton);
    addAndMakeVisible (resetButton);
    addAndMakeVisible (pluginList);
    addAndMakeVisible (pluginSearch);
    addAndMakeVisible (sampleRateBox);
    addAndMakeVisible (bufferSizeBox);
    addAndMakeVisible (signalBox);
    addAndMakeVisible (baselineSlider);
    addAndMakeVisible (monitorToggle);
    addAndMakeVisible (statusLabel);
    addAndMakeVisible (scanProgress);

    pluginList.setTextWhenNothingSelected ("Select a scanned plugin");
    pluginList.setTextWhenNoChoicesAvailable ("No scanned plugins");
    pluginSearch.setTextToShowWhenEmpty ("Search name, maker or format...", PoiseTheme::secondary());
    pluginSearch.setName ("Search scanned plugins");
    pluginSearch.setTooltip ("Filter scanned plugins by name, manufacturer, format or category. Escape clears the search.");
    pluginSearch.setMultiLine (false);
    // Printable keys, including Space, belong to the editor while it has focus.
    pluginSearch.setScrollbarsShown (false);
    pluginSearch.setSelectAllWhenFocused (true);
    pluginSearch.onTextChange = [this] { refreshPluginList(); };
    pluginSearch.onEscapeKey = [this] { pluginSearch.clear(); };
    pluginSearch.onReturnKey = [this]
    {
        if (pluginList.getNumItems() == 1)
            pluginList.setSelectedId (pluginList.getItemId (0), juce::sendNotificationSync);
        else if (pluginList.getNumItems() > 1)
            pluginList.showPopup();
    };
    pluginList.onChange = [this]
    {
        if (refreshingPluginList)
            return;
        const auto index = pluginList.getSelectedId() - 1;
        if (juce::isPositiveAndBelow (index, descriptions.size()))
            loadDescription (descriptions.getReference (index));
    };

    scanButton.onClick = [this]
    {
        if (scanner.isRunning())
        {
            scanner.requestStop();
            return;
        }
        operationStatus = "Scanning installed plugins...";
        scanner.start();
    };
    scanButton.setTooltip ("Find newly installed plugins. While scanning, click to stop.");
    rescanButton.setTooltip ("Scan all plugins again, including previously failed or skipped plugins. Large Waves bundles may take a few minutes.");
    rescanButton.onClick = [this]
    {
        operationStatus = "Rescanning all plugins, including skipped files...";
        scanner.start (true);
    };
    loadFileButton.onClick = [this] { choosePluginFile(); };
    editorButton.onClick = [this] { openPluginEditor(); };
    unloadButton.onClick = [this] { unloadPlugin(); };
    measureButton.onClick = [this]
    {
        const auto current = engine.getSnapshot();
        engine.setMeasuring (! current.measuring);
        dashboard.clearHistory();
        operationStatus = current.measuring ? "Measurement paused." : "Measuring real processBlock callbacks.";
    };
    resetButton.onClick = [this]
    {
        engine.resetStatistics();
        dashboard.clearHistory();
        operationStatus = "Statistics and history reset.";
    };

    for (const auto rate : { 44100, 48000, 88200, 96000, 192000 })
        sampleRateBox.addItem (juce::String (rate / 1000.0) + " kHz", rate);
    sampleRateBox.setSelectedId (static_cast<int> (AnalyzerDefaults::sampleRate), juce::dontSendNotification);
    for (const auto buffer : { 64, 128, 256, 512, 1024, 2048 })
        bufferSizeBox.addItem (juce::String (buffer) + " samples", buffer);
    bufferSizeBox.setSelectedId (AnalyzerDefaults::bufferSize, juce::dontSendNotification);
    sampleRateBox.onChange = [this] { applyAudioSetup(); };
    bufferSizeBox.onChange = [this] { applyAudioSetup(); };

    signalBox.addItem ("1 kHz sine / -20 dBFS", 1);
    signalBox.addItem ("Pink noise", 2);
    signalBox.addItem ("Silence", 3);
    signalBox.setSelectedId (2, juce::dontSendNotification);
    engine.setTestSignal (HostEngine::TestSignal::pinkNoise);
    signalBox.onChange = [this]
    {
        engine.setTestSignal (static_cast<HostEngine::TestSignal> (signalBox.getSelectedId() - 1));
        engine.resetStatistics();
        dashboard.clearHistory();
    };

    baselineSlider.setRange (0.5, 5.0, 0.1);
    baselineSlider.setValue (2.0, juce::dontSendNotification);
    baselineSlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 22);
    baselineSlider.setTooltip ("CPU percentage assigned to one normal plugin instance.");
    baselineSlider.onValueChange = [this]
    {
        dashboard.setNormalPluginBaseline (baselineSlider.getValue());
    };
    monitorToggle.setToggleState (false, juce::dontSendNotification);
    monitorToggle.setTooltip ("Muted by default. Enable only at a safe monitoring level.");
    monitorToggle.onClick = [this] { engine.setMonitorAudio (monitorToggle.getToggleState()); };

    statusLabel.setJustificationType (juce::Justification::topLeft);
    statusLabel.setFont (juce::Font (juce::FontOptions (PoiseTheme::fontFamily(), 11.0f, juce::Font::plain)));
    statusLabel.setColour (juce::Label::textColourId, PoiseTheme::secondary());
    statusLabel.setInterceptsMouseClicks (false, false);

    refreshPluginList();
    const auto audioError = engine.initialise();
    if (audioError.isNotEmpty())
        operationStatus = "Audio device error: " + audioError;
    syncAudioControls();
    setSize (1280, 860);
    startTimerHz (20);
}

MainComponent::~MainComponent()
{
    stopTimer();
    scanner.onFinished = nullptr;
    scanner.stop();
    closePluginEditor();
    engine.shutdown();
    fileChooser.reset();
    setLookAndFeel (nullptr);
}

void MainComponent::paint (juce::Graphics& g)
{
    const auto background = PoiseTheme::background();
    const auto panel = PoiseTheme::panel();
    const auto line = PoiseTheme::border();
    const auto text = PoiseTheme::text();
    const auto dim = PoiseTheme::secondary();
    g.fillAll (background);
    g.setColour (panel);
    g.fillRect (0, 0, getWidth(), 52);
    g.setColour (line);
    g.drawHorizontalLine (51, 0.0f, static_cast<float> (getWidth()));
    PoiseBranding::drawMark (g, { 24.0f, 14.0f, 53.0f, 24.0f }, text);
    g.setColour (line);
    g.drawVerticalLine (100, 15.0f, 38.0f);
    juce::Font titleFont (PoiseTheme::font (18.0f));
    titleFont.setExtraKerningFactor (0.10f);
    g.setFont (titleFont);
    g.setColour (text);
    g.drawText ("PLUGIN LOAD ANALYZER", 122, 0, 430, 52, juce::Justification::centredLeft);

    const juce::Rectangle<float> controls (12.0f, 64.0f, 284.0f, static_cast<float> (getHeight() - 76));
    g.setColour (panel);
    g.fillRoundedRectangle (controls, 6.0f);
    g.setColour (line);
    g.drawRoundedRectangle (controls, 6.0f, 1.0f);
    g.setFont (juce::Font (juce::FontOptions (PoiseTheme::fontFamily(), 10.0f, juce::Font::plain)));
    g.setColour (dim);
    g.drawText ("PLUGIN", 28, 78, 240, 20, juce::Justification::centredLeft);
    g.drawText ("SAMPLE RATE", 28, 468, 240, 20, juce::Justification::centredLeft);
    g.drawText ("BUFFER SIZE", 28, 526, 240, 20, juce::Justification::centredLeft);
    g.drawText ("TEST SIGNAL", 28, 584, 240, 20, juce::Justification::centredLeft);
    g.drawText ("NORMAL PLUGIN BASELINE / CPU %", 28, 642, 250, 20, juce::Justification::centredLeft);
    g.setColour (line);
    g.drawHorizontalLine (454, 28.0f, 280.0f);
    g.setFont (juce::Font (juce::FontOptions (PoiseTheme::fontFamily(), 8.0f, juce::Font::plain)));
    g.setColour (dim);
    g.drawText ("CPU = CALLBACK TIME / BUFFER WINDOW", 28, 782, 250, 18, juce::Justification::centredLeft);
    g.drawText ("MEMORY = RESIDENT DELTA AFTER LOAD", 28, 798, 250, 18, juce::Justification::centredLeft);
}

void MainComponent::resized()
{
    appearanceBox.setBounds (getWidth() - 126, 13, 108, 26);
    analysisTabs.setBounds (308, 64, getWidth() - 320, getHeight() - 76);
    pluginSearch.setBounds (28, 102, 252, 30);
    pluginList.setBounds (28, 140, 252, 32);
    scanButton.setBounds (28, 182, 172, 30);
    rescanButton.setBounds (206, 182, 74, 30);
    loadFileButton.setBounds (28, 218, 252, 30);
    statusLabel.setBounds (28, 254, 252, 42);
    scanProgress.setBounds (28, 302, 252, 10);
    editorButton.setBounds (28, 320, 164, 32);
    unloadButton.setBounds (198, 320, 82, 32);
    measureButton.setBounds (28, 366, 252, 38);
    resetButton.setBounds (28, 410, 252, 32);
    sampleRateBox.setBounds (28, 490, 252, 30);
    bufferSizeBox.setBounds (28, 548, 252, 30);
    signalBox.setBounds (28, 606, 252, 30);
    baselineSlider.setBounds (28, 664, 252, 62);
    monitorToggle.setBounds (28, 736, 252, 30);
}

void MainComponent::timerCallback()
{
    const auto snapshot = engine.getSnapshot();
    dashboard.updateSnapshot (snapshot);
    computerTolerance.updateSnapshot (snapshot);
    scanProgressValue = scanner.getProgress();
    const auto busy = scanner.isScanning() || importRunning.load();
    statusLabel.setText (scanner.isScanning() ? scanner.getStatus() : operationStatus, juce::dontSendNotification);
    scanButton.setButtonText (scanner.isScanning() ? "Stop Scan" : "Scan Plugins");
    scanButton.setEnabled (! importRunning.load());
    rescanButton.setEnabled (! busy);
    loadFileButton.setEnabled (! busy);
    pluginList.setEnabled (! busy && pluginList.getNumItems() > 0);
    measureButton.setEnabled (snapshot.loaded);
    measureButton.setButtonText (snapshot.measuring ? "Stop Measurement" : "Start Measurement");
    editorButton.setEnabled (snapshot.loaded);
    unloadButton.setEnabled (snapshot.loaded);
    scanProgress.setVisible (scanner.isScanning());
    syncAudioControls();
}

bool MainComponent::reloadPluginRegistry()
{
    const auto xml = juce::parseXML (DCCIFiles::pluginRegistry());
    if (xml == nullptr || ! xml->hasTagName ("KNOWNPLUGINS"))
        return false;

    knownPlugins.recreateFromXml (*xml);
    return true;
}

void MainComponent::refreshPluginList()
{
    refreshingPluginList = true;
    pluginList.clear (juce::dontSendNotification);
    descriptions = knownPlugins.getTypes();
    std::sort (descriptions.begin(), descriptions.end(), [] (const auto& left, const auto& right)
    {
        return left.name.compareIgnoreCase (right.name) < 0;
    });
    for (int index = 0; index < descriptions.size(); ++index)
    {
        const auto& description = descriptions.getReference (index);
        if (matchesPluginSearch (description, pluginSearch.getText()))
        {
            // IDs refer to the complete sorted registry, never the filtered row.
            pluginList.addItem (description.name + "  [" + description.pluginFormatName + "]", index + 1);
            if (pluginSearchIdentity (description) == selectedPluginIdentity)
                pluginList.setSelectedId (index + 1, juce::dontSendNotification);
        }
    }
    pluginList.setTextWhenNothingSelected (pluginList.getNumItems() == 0
        ? (descriptions.isEmpty() ? "Scan plugins to get started" : "No matching plugins")
        : "Select a scanned plugin (" + juce::String (pluginList.getNumItems()) + ")");
    pluginList.setTextWhenNoChoicesAvailable (descriptions.isEmpty() ? "No scanned plugins" : "No matching plugins");
    refreshingPluginList = false;
}

void MainComponent::loadDescription (const juce::PluginDescription& description)
{
    // Copy before asynchronous work or a subsequent registry refresh.
    const auto requested = description;
    selectedPluginIdentity = pluginSearchIdentity (requested);
    const auto generation = ++pluginLoadGeneration;
    closePluginEditor();
    engine.unloadPlugin();
    dashboard.clearHistory();
    engine.captureMemoryBaseline();
    operationStatus = "Loading " + requested.name + "...";
    const auto setup = engine.getSnapshot();
    formatManager.createPluginInstanceAsync (requested,
        setup.sampleRate,
        setup.bufferSize,
        [safe = juce::Component::SafePointer<MainComponent> (this), generation] (std::unique_ptr<juce::AudioPluginInstance> instance,
                                                                    const juce::String& error)
        {
            if (auto* self = safe.getComponent())
            {
                if (self->pluginLoadGeneration != generation)
                    return;
                if (instance == nullptr)
                {
                    self->operationStatus = "Load failed: " + error;
                    return;
                }
                const auto name = instance->getName();
                self->engine.adoptPlugin (std::move (instance));
                self->operationStatus = name + " loaded. Start measurement when ready.";
            }
        });
}

void MainComponent::choosePluginFile()
{
   #if JUCE_MAC
    fileChooser = std::make_unique<juce::FileChooser> ("Select a VST3 or Audio Unit plugin",
        juce::File::getSpecialLocation (juce::File::userHomeDirectory),
        "*.vst3;*.component");
   #else
    fileChooser = std::make_unique<juce::FileChooser> ("Select a VST3 plugin",
        juce::File::getSpecialLocation (juce::File::userHomeDirectory), "*.vst3", false);
   #endif
    auto chooserFlags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
   #if ! JUCE_MAC
    // Windows VST3s may be a module file or a directory bundle.
    chooserFlags |= juce::FileBrowserComponent::canSelectDirectories;
   #endif
    fileChooser->launchAsync (chooserFlags,
        [safe = juce::Component::SafePointer<MainComponent> (this)] (const juce::FileChooser& chooser)
        {
            if (auto* self = safe.getComponent())
                if (const auto file = chooser.getResult(); file.exists())
                    self->scanPluginFile (file);
        });
}

void MainComponent::scanPluginFile (const juce::File& file)
{
    juce::String formatName;
    if (file.getFileExtension().equalsIgnoreCase (".vst3")) formatName = "VST3";
   #if JUCE_MAC
    else if (file.getFileExtension().equalsIgnoreCase (".component")) formatName = "AudioUnit";
   #endif
    else
    {
        operationStatus = "Unsupported file. Choose a compatible plugin bundle.";
        return;
    }
    if (importRunning.exchange (true))
        return;
    const auto worker = DCCIFiles::scanWorker();
    if (! worker.existsAsFile())
    {
        importRunning.store (false);
        operationStatus = "The scanner helper is missing. Rebuild or reinstall the application.";
        return;
    }
    const auto temporary = DCCIFiles::supportDirectory().getChildFile ("ScanTemp");
    temporary.createDirectory();
    const auto output = temporary.getNonexistentChildFile ("import", ".xml");
    operationStatus = "Isolated scan: " + file.getFileName() + "...";
    std::thread ([safe = juce::Component::SafePointer<MainComponent> (this), worker, formatName, file, output]() mutable
    {
        juce::StringArray command { worker.getFullPathName(), "--scan", formatName,
                                    file.getFullPathName(), output.getFullPathName() };
        juce::ChildProcess process;
        const auto started = process.start (command, 0);
        bool finished = false;
        juce::uint32 exitCode = 0;
        const auto deadline = juce::Time::getMillisecondCounterHiRes()
                            + PluginScanPolicy::timeoutMs (file.getFullPathName());
        if (started)
        {
            while (juce::Time::getMillisecondCounterHiRes() < deadline)
            {
                if (process.waitForProcessToFinish (50))
                {
                    finished = true;
                    exitCode = process.getExitCode();
                    break;
                }
            }
        }
        if (started && ! finished)
        {
            process.kill();
            process.waitForProcessToFinish (1000);
        }

        juce::Array<juce::PluginDescription> found;
        juce::String error;
        if (! started) error = "Could not launch the scanner helper.";
        else if (! finished) error = "Plugin scan timed out.";
        else if (exitCode != 0) error = "Plugin scan failed with code " + juce::String (static_cast<int> (exitCode)) + ".";
        else if (auto xml = juce::parseXML (output); xml != nullptr && xml->hasTagName ("DCCI_SCAN"))
        {
            for (const auto* child : xml->getChildIterator())
            {
                juce::PluginDescription description;
                if (description.loadFromXml (*child))
                    found.add (description);
            }
            if (found.isEmpty()) error = "No compatible plugin descriptions were returned.";
        }
        else error = "The scanner returned an invalid result.";
        output.deleteFile();
        juce::MessageManager::callAsync ([safe, found, error]() mutable
        {
            if (auto* self = safe.getComponent())
                self->importFinished (found, error);
        });
    }).detach();
}

void MainComponent::importFinished (const juce::Array<juce::PluginDescription>& found, const juce::String& error)
{
    importRunning.store (false);
    if (error.isNotEmpty())
    {
        operationStatus = error;
        return;
    }
    for (const auto& description : found)
        knownPlugins.addType (description);
    savePluginRegistry();
    refreshPluginList();
    operationStatus = "Isolated scan complete. Loading " + found.getFirst().name + "...";
    loadDescription (found.getFirst());
}

void MainComponent::openPluginEditor()
{
    if (editorWindow != nullptr)
    {
        editorWindow->toFront (true);
        return;
    }
    auto* plugin = engine.getPlugin();
    if (plugin == nullptr)
        return;
    std::unique_ptr<juce::AudioProcessorEditor> editor (plugin->createEditorAndMakeActive());
    if (editor == nullptr)
        editor = std::make_unique<juce::GenericAudioProcessorEditor> (*plugin);
    const auto canResize = editor->isResizable();
    editorWindow = std::make_unique<EditorWindow> ([safe = juce::Component::SafePointer<MainComponent> (this)]
    {
        if (auto* self = safe.getComponent()) self->closePluginEditor();
    });
    editorWindow->setName (plugin->getName());
    editorWindow->setResizable (canResize, false);
    // setContentOwned sizes the window around the editor, including its frame.
    // Using the editor's dimensions as the *outer* bounds would shrink AU views.
    editorWindow->setContentOwned (editor.release(), true);
    editorWindow->centreAroundComponent (this, editorWindow->getWidth(), editorWindow->getHeight());
    editorWindow->setVisible (true);
    editorWindow->toFront (true);
}

void MainComponent::closePluginEditor()
{
    editorWindow.reset();
}

void MainComponent::unloadPlugin()
{
    closePluginEditor();
    engine.unloadPlugin();
    dashboard.clearHistory();
    selectedPluginIdentity.clear();
    ++pluginLoadGeneration;
    pluginList.setSelectedId (0, juce::dontSendNotification);
    operationStatus = "Plugin unloaded. Select another plugin to continue.";
}

void MainComponent::applyAudioSetup()
{
    const auto error = engine.applyAudioSetup (sampleRateBox.getSelectedId(), bufferSizeBox.getSelectedId());
    syncAudioControls();
    dashboard.clearHistory();
    operationStatus = error.isNotEmpty() ? "Audio setup error: " + error
                                         : "Audio setup applied. Statistics reset.";
}

void MainComponent::syncAudioControls()
{
    const auto setup = engine.getSnapshot();
    const auto rate = static_cast<int> (setup.sampleRate);
    if (sampleRateBox.indexOfItemId (rate) < 0 && rate > 0)
        sampleRateBox.addItem (juce::String (setup.sampleRate / 1000.0) + " kHz", rate);
    if (bufferSizeBox.indexOfItemId (setup.bufferSize) < 0 && setup.bufferSize > 0)
        bufferSizeBox.addItem (juce::String (setup.bufferSize) + " samples", setup.bufferSize);
    sampleRateBox.setSelectedId (rate, juce::dontSendNotification);
    bufferSizeBox.setSelectedId (setup.bufferSize, juce::dontSendNotification);
}

void MainComponent::savePluginRegistry()
{
    DCCIFiles::supportDirectory().createDirectory();
    if (auto xml = knownPlugins.createXml())
        DCCIFiles::pluginRegistry().replaceWithText (xml->toString());
}
