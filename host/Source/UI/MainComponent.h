#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <unordered_map>
#include "../AudioEngine/AudioEngine.h"
#include "../Streaming/RTPServer.h"
#include "../Streaming/WebSocketServer.h"
#include "../Discovery/BonjourAdvertiser.h"
#include "../Session/SessionManager.h"
#include "MixerPanel.h"
#include "MonithorLookAndFeel.h"
#include "IconTextButton.h"
#include "AppIcons.h"
#include "PluginManagerWindow.h"

class MainComponent : public juce::Component,
                      private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    // ── Engine ────────────────────────────────────────────────────────────────
    AudioEngine       audioEngine;
    RTPServer         rtpServer;
    WebSocketServer   wsServer;
    BonjourAdvertiser bonjour;

    // ── Top bar (row 1) ───────────────────────────────────────────────────────
    juce::Label       titleLabel;
    juce::ComboBox    deviceSelector;
    juce::Label       deviceLabel   { {}, "Device:" };
    IconTextButton    startButton   { "Start", AppIcons::kPlay  };
    IconTextButton    stopButton    { "Stop",  AppIcons::kStop  };
    IconTextButton    scanButton    { "Plugins", AppIcons::kScan };
    juce::Label       statusLabel;

    // ── Session bar (row 2) ───────────────────────────────────────────────────
    juce::Label       sessionLabel  { {}, "Session:" };
    juce::Label       sessionNameLabel;
    IconTextButton    saveButton    { "Save", AppIcons::kSave };
    IconTextButton    loadButton    { "Load", AppIcons::kLoad };

    // ── Mixer panel (main area) ───────────────────────────────────────────────
    MixerPanel        mixerPanel;

    // ── Bottom bar ────────────────────────────────────────────────────────────
    juce::TextEditor  logBox;
    juce::Label       clientsLabel  { {}, "Clientes:" };
    juce::ListBox     clientsBox;
    juce::StringArray clientRows;

    MonithorLookAndFeel lf;

    bool serverRunning  = false;
    int  timerTickCount = 0;

    // For computing per-client throughput (bytes/s) in the stats display
    std::unordered_map<int, uint64_t> prevBytesSent;

    juce::String currentSessionName { "Unsaved" };

    void setupCallbacks();
    void startServer();
    void stopServer();
    void startScan();
    void log(const juce::String& msg);
    void refreshDeviceList();
    void timerCallback() override;

    void saveSession();
    void loadSession();
    void applySession(const SessionManager::Session& s);
    void buildSessionSnapshot(SessionManager::Session& out);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
