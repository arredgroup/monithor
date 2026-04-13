#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "UI/MainComponent.h"
#if JUCE_MAC
 #include "Native/MacAlertSuppressor.h"
 #include "Native/MacProcessArgs.h"
#endif

// ── Out-of-process plugin scan mode ──────────────────────────────────────────
// When launched with "--scan-plugin <FormatName> <identifier>", this process
// scans a single plugin file, writes matching PluginDescription XML to stdout,
// and exits.  The parent process parses the output; if this child crashes, the
// parent treats it as a failed plugin and continues scanning.
#if JUCE_MAC
static void performSinglePluginScan(const juce::String& formatName,
                                     const juce::String& identifier)
{
    MacAlertSuppressor suppressor; // auto-dismiss any NSAlerts shown by the plugin

    juce::AudioPluginFormatManager mgr;
#if JUCE_PLUGINHOST_VST3
    mgr.addFormat(std::make_unique<juce::VST3PluginFormat>());
#endif
#if JUCE_PLUGINHOST_AU
    mgr.addFormat(std::make_unique<juce::AudioUnitPluginFormat>());
#endif

    for (int i = 0; i < mgr.getNumFormats(); ++i)
    {
        auto* fmt = mgr.getFormat(i);
        if (fmt->getName() != formatName)
            continue;

        juce::KnownPluginList dummy;
        juce::OwnedArray<juce::PluginDescription> found;
        dummy.scanAndAddFile(identifier, false, found, *fmt);

        if (!found.isEmpty())
        {
            juce::XmlElement root("PLUGINS");
            for (auto* d : found)
                root.addChildElement(d->createXml().release());
            std::cout << root.toString().toStdString() << std::flush;
        }
        return;
    }
}
#endif

// ─────────────────────────────────────────────────────────────────────────────

class MonithorApplication : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override    { return JUCE_APPLICATION_NAME_STRING; }
    const juce::String getApplicationVersion() override { return JUCE_APPLICATION_VERSION_STRING; }
    bool moreThanOneInstanceAllowed() override           { return true; }

    void initialise(const juce::String&) override
    {
#if JUCE_MAC
        // Use NSProcessInfo to get raw args (preserves spaces in paths).
        auto args = mac_get_process_args();
        for (int i = 1; i < args.size() - 2; ++i)
        {
            if (args[i] == "--scan-plugin")
            {
                performSinglePluginScan(args[i + 1], args[i + 2]);
                juce::MessageManager::callAsync([this] { quit(); });
                return;
            }
        }
#endif
        mainWindow = std::make_unique<MainWindow>(getApplicationName());
    }

    void shutdown() override { mainWindow.reset(); }

    void systemRequestedQuit() override { quit(); }

    void anotherInstanceStarted(const juce::String&) override {}

    //==========================================================================
    class MainWindow : public juce::DocumentWindow
    {
    public:
        MainWindow(juce::String name)
            : DocumentWindow(name,
                             juce::Desktop::getInstance().getDefaultLookAndFeel()
                                 .findColour(juce::ResizableWindow::backgroundColourId),
                             DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar(true);
            setContentOwned(new MainComponent(), true);
            setResizable(true, true);
            centreWithSize(getWidth(), getHeight());
            setVisible(true);
        }

        void closeButtonPressed() override
        {
            JUCEApplication::getInstance()->systemRequestedQuit();
        }

    private:
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainWindow)
    };

private:
    std::unique_ptr<MainWindow> mainWindow;
};

START_JUCE_APPLICATION(MonithorApplication)
