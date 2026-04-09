#include "MainComponent.h"

static constexpr int kWebSocketPort = 8765;

MainComponent::MainComponent()
{
    setSize(720, 560);

    titleLabel.setText("Monithor Host", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(24.0f, juce::Font::bold));
    addAndMakeVisible(titleLabel);

    addAndMakeVisible(deviceLabel);
    addAndMakeVisible(deviceSelector);
    refreshDeviceList();

    startButton.onClick = [this] { startServer(); };
    stopButton.onClick  = [this] { stopServer(); };
    stopButton.setEnabled(false);
    addAndMakeVisible(startButton);
    addAndMakeVisible(stopButton);

    scanButton.onClick = [this] {
        log("Scanning plugins...");
        audioEngine.getPluginHost().scanForPlugins([this](int n) {
            juce::MessageManager::callAsync([this, n] {
                log("Plugin scan complete. Found: " + juce::String(n));
            });
        });
    };
    addAndMakeVisible(scanButton);

    statusLabel.setText("Server stopped", juce::dontSendNotification);
    statusLabel.setColour(juce::Label::textColourId, juce::Colours::orange);
    addAndMakeVisible(statusLabel);

    logBox.setMultiLine(true);
    logBox.setReadOnly(true);
    logBox.setScrollbarsShown(true);
    logBox.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 11.0f, 0));
    addAndMakeVisible(logBox);

    addAndMakeVisible(clientsLabel);
    addAndMakeVisible(clientsBox);

    setupCallbacks();
    startTimer(1000);
}

MainComponent::~MainComponent()
{
    stopTimer();
    stopServer();
}

void MainComponent::setupCallbacks()
{
    WebSocketServer::Callbacks cb;

    cb.onClientConnected = [this](const std::string& addr) -> std::shared_ptr<ClientSession> {
        auto session = audioEngine.addSession(addr, 0); // port TBD: client sends it
        juce::MessageManager::callAsync([this, addr] {
            log("Client connected: " + juce::String(addr));
        });

        // Send full state
        auto names = audioEngine.getChannelNames();
        auto state = session->buildFullState(names);
        wsServer.sendFullState(session->getId(), state);

        rtpServer.syncSessions(audioEngine.getSessions());
        return session;
    };

    cb.onClientDisconnected = [this](int clientId) {
        audioEngine.removeSession(clientId);
        rtpServer.syncSessions(audioEngine.getSessions());
        juce::MessageManager::callAsync([this, clientId] {
            log("Client disconnected: id=" + juce::String(clientId));
        });
    };

    cb.onCommand = [this](std::shared_ptr<ClientSession> session, const json& cmd) {
        std::string command = cmd.value("cmd", "");

        if (command == "SET_CHANNEL_VOLUME")
            session->setChannelVolume(cmd["channel"], (float)cmd["value"]);
        else if (command == "SET_CHANNEL_PAN")
            session->setChannelPan(cmd["channel"], (float)cmd["value"]);
        else if (command == "MUTE_CHANNEL")
            session->setChannelMute(cmd["channel"], (bool)cmd["muted"]);
        else if (command == "SET_EQ_BAND")
            session->setEQBand(cmd["band"], (float)cmd["gain_db"]);
        else if (command == "SET_COMPRESSOR")
        {
            CompressorState c;
            c.threshold = cmd.value("threshold", -12.0f);
            c.ratio     = cmd.value("ratio",      2.0f);
            c.attack    = cmd.value("attack",      5.0f);
            c.release   = cmd.value("release",    80.0f);
            c.enabled   = cmd.value("enabled",   false);
            session->setCompressor(c);
        }
        else if (command == "SET_STREAM_BITRATE")
            session->setStreamBitrate(cmd.value("kbps", 192));
    };

    wsServer.start(std::move(cb));

    audioEngine.setMixReadyCallback([this](int si, const juce::AudioBuffer<float>& buf, int ns) {
        auto sessions = audioEngine.getSessions();
        if (si < (int)sessions.size())
            rtpServer.pushMix(si, sessions[si], buf, ns);
    });
}

void MainComponent::startServer()
{
    if (serverRunning) return;

    int selectedDevice = deviceSelector.getSelectedItemIndex();
    juce::String deviceName = deviceSelector.getItemText(selectedDevice);

    if (!audioEngine.openDevice("CoreAudio", deviceName, 48000, 256))
    {
        log("ERROR: Could not open audio device: " + deviceName);
        return;
    }

    rtpServer.start();
    bonjour.start(kWebSocketPort);

    serverRunning = true;
    startButton.setEnabled(false);
    stopButton.setEnabled(true);
    statusLabel.setText("Server running — port " + juce::String(kWebSocketPort),
                        juce::dontSendNotification);
    statusLabel.setColour(juce::Label::textColourId, juce::Colours::lightgreen);
    log("Server started. WebSocket port: " + juce::String(kWebSocketPort));
    log("Audio device: " + deviceName + " @ 48kHz / 256 samples");
    log("Channels: " + juce::String(audioEngine.getNumChannels()));
}

void MainComponent::stopServer()
{
    if (!serverRunning) return;
    bonjour.stop();
    rtpServer.stop();
    wsServer.stop();
    audioEngine.closeDevice();

    serverRunning = false;
    startButton.setEnabled(true);
    stopButton.setEnabled(false);
    statusLabel.setText("Server stopped", juce::dontSendNotification);
    statusLabel.setColour(juce::Label::textColourId, juce::Colours::orange);
    log("Server stopped.");
}

void MainComponent::log(const juce::String& msg)
{
    auto now = juce::Time::getCurrentTime().toString(false, true, true, true);
    logBox.moveCaretToEnd();
    logBox.insertTextAtCaret("[" + now + "] " + msg + "\n");
}

void MainComponent::refreshDeviceList()
{
    deviceSelector.clear();
    juce::AudioDeviceManager tmp;
    tmp.initialise(32, 0, nullptr, false);
    if (auto* dev = tmp.getCurrentAudioDevice())
    {
        auto names = tmp.getAvailableDeviceTypes();
        for (auto* t : names)
        {
            for (auto& n : t->getDeviceNames(true))
                deviceSelector.addItem(n, deviceSelector.getNumItems() + 1);
        }
    }
    deviceSelector.setSelectedItemIndex(0);
}

void MainComponent::timerCallback()
{
    // Refresh client list display
    auto sessions = audioEngine.getSessions();
    clientRows.clear();
    for (auto& s : sessions)
        clientRows.add(juce::String(s->getId()) + ": " +
                       juce::String(s->getRemoteAddress()) +
                       "  [" + juce::String(s->getStreamBitrate()) + " kbps]");
    clientsBox.updateContent();
}

void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff1e1e2e));
}

void MainComponent::resized()
{
    auto area = getLocalBounds().reduced(12);

    titleLabel.setBounds(area.removeFromTop(36));
    area.removeFromTop(4);

    auto deviceRow = area.removeFromTop(28);
    deviceLabel.setBounds(deviceRow.removeFromLeft(110));
    deviceSelector.setBounds(deviceRow);
    area.removeFromTop(6);

    auto buttonRow = area.removeFromTop(32);
    startButton.setBounds(buttonRow.removeFromLeft(130));
    buttonRow.removeFromLeft(8);
    stopButton.setBounds(buttonRow.removeFromLeft(130));
    buttonRow.removeFromLeft(8);
    scanButton.setBounds(buttonRow.removeFromLeft(130));
    area.removeFromTop(6);

    statusLabel.setBounds(area.removeFromTop(24));
    area.removeFromTop(4);

    auto bottom = area;
    auto clientsArea = bottom.removeFromRight(200);
    clientsLabel.setBounds(clientsArea.removeFromTop(20));
    clientsBox.setBounds(clientsArea);

    logBox.setBounds(bottom);
}
