#include "MainComponent.h"

static constexpr int kWebSocketPort = 8765;

MainComponent::MainComponent()
    : mixerPanel(audioEngine)
{
    setSize(960, 640);

    // ── Title ──────────────────────────────────────────────────────────────────
    titleLabel.setText("MONITHOR", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(16.0f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xff89dceb));
    addAndMakeVisible(titleLabel);

    // ── Device selector ────────────────────────────────────────────────────────
    addAndMakeVisible(deviceLabel);
    addAndMakeVisible(deviceSelector);
    refreshDeviceList();

    // ── Buttons ────────────────────────────────────────────────────────────────
    startButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff40a02b));
    startButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    startButton.onClick = [this] { startServer(); };
    addAndMakeVisible(startButton);

    stopButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xffd20f39));
    stopButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    stopButton.onClick  = [this] { stopServer(); };
    stopButton.setEnabled(false);
    addAndMakeVisible(stopButton);

    scanButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff45475a));
    scanButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    scanButton.onClick = [this] {
        log("Escaneando plugins...");
        audioEngine.getPluginHost().scanForPlugins([this](int n) {
            juce::MessageManager::callAsync([this, n] {
                log("Scan completo. " + juce::String(n) + " plugins encontrados.");
            });
        });
    };
    addAndMakeVisible(scanButton);

    // ── Status ─────────────────────────────────────────────────────────────────
    statusLabel.setText("Servidor detenido", juce::dontSendNotification);
    statusLabel.setColour(juce::Label::textColourId, juce::Colours::orange);
    statusLabel.setFont(juce::Font(11.0f));
    addAndMakeVisible(statusLabel);

    // ── Mixer panel ────────────────────────────────────────────────────────────
    addAndMakeVisible(mixerPanel);

    // ── Log box ────────────────────────────────────────────────────────────────
    logBox.setMultiLine(true);
    logBox.setReadOnly(true);
    logBox.setScrollbarsShown(true);
    logBox.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 10.5f, 0));
    logBox.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff181825));
    logBox.setColour(juce::TextEditor::textColourId,       juce::Colours::white70);
    addAndMakeVisible(logBox);

    // ── Clients list ───────────────────────────────────────────────────────────
    clientsLabel.setColour(juce::Label::textColourId, juce::Colours::white54);
    clientsLabel.setFont(juce::Font(11.0f, juce::Font::bold));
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
        auto session = audioEngine.addSession(addr, 0);
        juce::MessageManager::callAsync([this, addr] {
            log("Cliente conectado: " + juce::String(addr));
        });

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
            log("Cliente desconectado: id=" + juce::String(clientId));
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

    juce::String deviceName = deviceSelector.getText();
    if (!audioEngine.openDevice("CoreAudio", deviceName, 48000, 256))
    {
        log("ERROR: No se pudo abrir el dispositivo: " + deviceName);
        return;
    }

    rtpServer.start();
    bonjour.start(kWebSocketPort);

    // Rebuild mixer panel now that channels are known
    mixerPanel.rebuild();

    serverRunning = true;
    startButton.setEnabled(false);
    stopButton.setEnabled(true);
    statusLabel.setText("Activo — puerto " + juce::String(kWebSocketPort),
                        juce::dontSendNotification);
    statusLabel.setColour(juce::Label::textColourId, juce::Colour(0xffa6e3a1));
    log("Servidor iniciado. WebSocket: " + juce::String(kWebSocketPort));
    log("Dispositivo: " + deviceName + "  Canales: " +
        juce::String(audioEngine.getNumChannels()));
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
    statusLabel.setText("Servidor detenido", juce::dontSendNotification);
    statusLabel.setColour(juce::Label::textColourId, juce::Colours::orange);
    log("Servidor detenido.");
}

void MainComponent::log(const juce::String& msg)
{
    auto now = juce::Time::getCurrentTime().toString(false, true, true, false);
    logBox.moveCaretToEnd();
    logBox.insertTextAtCaret("[" + now + "] " + msg + "\n");
}

void MainComponent::refreshDeviceList()
{
    deviceSelector.clear();
    juce::AudioDeviceManager tmp;
    tmp.initialise(32, 0, nullptr, false);
    for (auto* t : tmp.getAvailableDeviceTypes())
        for (auto& n : t->getDeviceNames(true))
            deviceSelector.addItem(n, deviceSelector.getNumItems() + 1);
    if (deviceSelector.getNumItems() > 0)
        deviceSelector.setSelectedItemIndex(0);
}

void MainComponent::timerCallback()
{
    // Refresh clients list
    auto sessions = audioEngine.getSessions();
    clientRows.clear();
    for (auto& s : sessions)
        clientRows.add(juce::String(s->getId()) + "  " +
                       juce::String(s->getRemoteAddress()) +
                       "  [" + juce::String(s->getStreamBitrate()) + " kbps]");
    clientsBox.updateContent();
}

void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff1e1e2e));

    // Top bar separator
    g.setColour(juce::Colour(0xff313244));
    g.drawHorizontalLine(50, 0.0f, (float)getWidth());

    // Bottom bar separator
    g.drawHorizontalLine(getHeight() - 130, 0.0f, (float)getWidth());
}

void MainComponent::resized()
{
    auto area = getLocalBounds();

    // ── Top bar (50px) ─────────────────────────────────────────────────────────
    auto topBar = area.removeFromTop(50).reduced(8, 8);
    titleLabel.setBounds(topBar.removeFromLeft(90));
    topBar.removeFromLeft(8);
    deviceLabel.setBounds(topBar.removeFromLeft(48));
    deviceSelector.setBounds(topBar.removeFromLeft(180));
    topBar.removeFromLeft(8);
    startButton.setBounds(topBar.removeFromLeft(58));
    topBar.removeFromLeft(4);
    stopButton.setBounds(topBar.removeFromLeft(58));
    topBar.removeFromLeft(8);
    scanButton.setBounds(topBar.removeFromLeft(100));
    topBar.removeFromLeft(8);
    statusLabel.setBounds(topBar);

    // ── Bottom bar (130px) ─────────────────────────────────────────────────────
    auto bottomBar = area.removeFromBottom(130).reduced(8, 4);
    auto clientsArea = bottomBar.removeFromRight(200);
    clientsLabel.setBounds(clientsArea.removeFromTop(18));
    clientsBox.setBounds(clientsArea);
    logBox.setBounds(bottomBar);

    // ── Mixer panel (remaining area) ───────────────────────────────────────────
    mixerPanel.setBounds(area);
}
