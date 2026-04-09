#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "../AudioEngine/AudioEngine.h"
#include "../Streaming/RTPServer.h"
#include "../Streaming/WebSocketServer.h"
#include "../Discovery/BonjourAdvertiser.h"
#include "MixerPanel.h"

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

    // ── Top bar ───────────────────────────────────────────────────────────────
    juce::Label       titleLabel;
    juce::ComboBox    deviceSelector;
    juce::Label       deviceLabel   { {}, "Device:" };
    juce::TextButton  startButton   { "Start" };
    juce::TextButton  stopButton    { "Stop" };
    juce::TextButton  scanButton    { "Scan Plugins" };
    juce::Label       statusLabel;

    // ── Mixer panel (main area) ───────────────────────────────────────────────
    MixerPanel        mixerPanel;

    // ── Bottom bar ────────────────────────────────────────────────────────────
    juce::TextEditor  logBox;
    juce::Label       clientsLabel  { {}, "Clientes:" };
    juce::ListBox     clientsBox;
    juce::StringArray clientRows;

    bool serverRunning = false;

    void setupCallbacks();
    void startServer();
    void stopServer();
    void log(const juce::String& msg);
    void refreshDeviceList();
    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
