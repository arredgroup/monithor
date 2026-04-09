#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "../AudioEngine/AudioEngine.h"
#include "../Streaming/RTPServer.h"
#include "../Streaming/WebSocketServer.h"
#include "../Discovery/BonjourAdvertiser.h"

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
    AudioEngine      audioEngine;
    RTPServer        rtpServer;
    WebSocketServer  wsServer;
    BonjourAdvertiser bonjour;

    // ── UI ────────────────────────────────────────────────────────────────────
    juce::Label       titleLabel;
    juce::TextButton  startButton  { "Start Server" };
    juce::TextButton  stopButton   { "Stop Server" };
    juce::TextButton  scanButton   { "Scan Plugins" };
    juce::Label       statusLabel;
    juce::TextEditor  logBox;

    juce::ComboBox    deviceSelector;
    juce::Label       deviceLabel  { {}, "Audio Device:" };

    // Clients list
    juce::Label         clientsLabel { {}, "Connected clients:" };
    juce::ListBox       clientsBox;
    juce::StringArray   clientRows;

    bool serverRunning = false;

    void setupCallbacks();
    void startServer();
    void stopServer();
    void log(const juce::String& msg);
    void refreshDeviceList();

    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
