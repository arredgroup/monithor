#include "MainComponent.h"
#include "UIColors.h"

static constexpr int kWebSocketPort = 8765;
static constexpr int kTopBarH       = 72;   // two rows: 44 device row + 28 session row
static constexpr int kBottomBarH    = 90;

static juce::File pluginCacheFile()
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
               .getChildFile("Monithor/plugin_cache.xml");
}

MainComponent::MainComponent()
    : mixerPanel(audioEngine)
{
    setSize(1024, 680);
    juce::LookAndFeel::setDefaultLookAndFeel(&lf);

    // ── Title ──────────────────────────────────────────────────────────────────
    titleLabel.setText("MONITHOR", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(13.0f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId, Colors::AccentBlue);
    addAndMakeVisible(titleLabel);

    // ── Device selector ────────────────────────────────────────────────────────
    deviceLabel.setText("Audio Device:", juce::dontSendNotification);
    addAndMakeVisible(deviceLabel);
    addAndMakeVisible(deviceSelector);
    refreshDeviceList();

    // ── Buttons ────────────────────────────────────────────────────────────────
    startButton.setColour(juce::TextButton::textColourOffId, Colors::AccentGreen);
    startButton.onClick = [this] { startServer(); };
    addAndMakeVisible(startButton);

    stopButton.setColour(juce::TextButton::textColourOffId, Colors::AccentRed);
    stopButton.onClick = [this] { stopServer(); };
    stopButton.setEnabled(false);
    addAndMakeVisible(stopButton);

    scanButton.onClick = [this] { startScan(); };
    addAndMakeVisible(scanButton);

    // ── Session bar ────────────────────────────────────────────────────────────
    sessionLabel.setFont(juce::Font(10.0f, juce::Font::bold));
    sessionLabel.setColour(juce::Label::textColourId, Colors::TextDim);
    addAndMakeVisible(sessionLabel);

    sessionNameLabel.setText(currentSessionName, juce::dontSendNotification);
    sessionNameLabel.setFont(juce::Font(10.0f));
    sessionNameLabel.setColour(juce::Label::textColourId, Colors::TextPrimary);
    addAndMakeVisible(sessionNameLabel);

    saveButton.setColour(juce::TextButton::textColourOffId, Colors::AccentBlue);
    saveButton.onClick = [this] { saveSession(); };
    addAndMakeVisible(saveButton);

    loadButton.setColour(juce::TextButton::textColourOffId, Colors::AccentBlue);
    loadButton.onClick = [this] { loadSession(); };
    addAndMakeVisible(loadButton);

    // ── Status ─────────────────────────────────────────────────────────────────
    statusLabel.setText(juce::String(juce::CharPointer_UTF8("\xe2\x97\x8f")) + " Server stopped",
                        juce::dontSendNotification);
    statusLabel.setColour(juce::Label::textColourId, Colors::TextDim);
    statusLabel.setFont(juce::Font(11.0f));
    addAndMakeVisible(statusLabel);

    // ── Mixer panel ────────────────────────────────────────────────────────────
    addAndMakeVisible(mixerPanel);

    // ── Log box ────────────────────────────────────────────────────────────────
    logBox.setMultiLine(true);
    logBox.setReadOnly(true);
    logBox.setScrollbarsShown(true);
    logBox.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 10.0f, 0));
    logBox.setColour(juce::TextEditor::backgroundColourId, Colors::Background);
    logBox.setColour(juce::TextEditor::textColourId,       Colors::TextDim);
    addAndMakeVisible(logBox);

    // ── Clients list ───────────────────────────────────────────────────────────
    clientsLabel.setText("Clients:", juce::dontSendNotification);
    clientsLabel.setColour(juce::Label::textColourId, Colors::TextDim);
    clientsLabel.setFont(juce::Font(10.0f, juce::Font::bold));
    addAndMakeVisible(clientsLabel);
    clientsBox.setRowHeight(34);
    addAndMakeVisible(clientsBox);

    // ── Load plugin cache or auto-scan on first run ────────────────────────────
    {
        auto cache = pluginCacheFile();
        if (cache.existsAsFile())
        {
            if (audioEngine.getPluginHost().loadPluginList(cache))
                log("Plugin cache: " +
                    juce::String(audioEngine.getPluginHost().getPluginList().getNumTypes()) +
                    " plugins loaded.");
        }
        else
        {
            // No cache yet (first run) — start scan automatically once the
            // message loop is running and the window is visible.
            juce::MessageManager::callAsync([this] { startScan(); });
        }
    }

    setupCallbacks();
    startTimer(50);  // 20 fps — drives VU meter updates on clients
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
            log("Client connected: " + juce::String(addr));
        });
        rtpServer.syncSessions(audioEngine.getSessions());
        return session;
    };

    // Socket is registered at this point — sendFullState will find it.
    cb.onClientReady = [this](std::shared_ptr<ClientSession> session) {
        auto names = audioEngine.getChannelNames();
        auto state = session->buildFullState(names);
        wsServer.sendFullState(session->getId(), state);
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
        else if (command == "PING")
        {
            json pong;
            pong["type"] = "PONG";
            pong["ts"]   = cmd.value("ts", (int64_t)0); // int64 — epoch ms overflows int32
            wsServer.sendToClient(session->getId(), pong);
        }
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
        log("ERROR: Could not open device: " + deviceName);
        return;
    }

    rtpServer.start();
    bonjour.start(kWebSocketPort);

    // Rebuild mixer panel now that channels are known
    mixerPanel.rebuild();

    serverRunning = true;
    startButton.setEnabled(false);
    stopButton.setEnabled(true);
    statusLabel.setText(juce::String(juce::CharPointer_UTF8("\xe2\x97\x8f")) +
                        " Running " +
                        juce::String(juce::CharPointer_UTF8("\xe2\x80\x94")) +
                        " port " + juce::String(kWebSocketPort),
                        juce::dontSendNotification);
    statusLabel.setColour(juce::Label::textColourId, Colors::AccentGreen);
    log("Server started. WebSocket: " + juce::String(kWebSocketPort));
    log("Device: " + deviceName + "  channels: " +
        juce::String(audioEngine.getNumChannels()));
}

void MainComponent::stopServer()
{
    if (!serverRunning) return;
    bonjour.stop();
    rtpServer.stop();
    wsServer.stop();
    audioEngine.closeDevice();   // destroys ChannelStrip objects (audioDeviceStopped)
    mixerPanel.rebuild();        // clears UI strips so no dangling ChannelStrip& remains

    serverRunning = false;
    startButton.setEnabled(true);
    stopButton.setEnabled(false);
    statusLabel.setText(juce::String(juce::CharPointer_UTF8("\xe2\x97\x8f")) + " Server stopped",
                        juce::dontSendNotification);
    statusLabel.setColour(juce::Label::textColourId, Colors::TextDim);
    log("Server stopped.");
}

void MainComponent::startScan()
{
    PluginManagerWindow::show(audioEngine.getPluginHost(), pluginCacheFile());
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
    // Broadcast RMS levels to all connected clients (20 fps)
    if (serverRunning && audioEngine.getNumChannels() > 0)
    {
        RmsUpdateMessage rms;
        for (int i = 0; i < audioEngine.getNumChannels(); ++i)
        {
            auto* strip = audioEngine.getChannelStrip(i);
            if (strip)
            {
                float l = strip->getRMSLeft();
                float r = strip->getRMSRight();
                rms.levels.push_back((l + r) * 0.5f);
            }
        }
        wsServer.broadcast(rms.toJson());
    }

    // Refresh clients list + streaming stats (throttle to 1 s — every 20th tick)
    if (++timerTickCount % 20 == 0)
    {
        auto sessions = audioEngine.getSessions();
        auto stats    = rtpServer.getAllClientStats();

        clientRows.clear();
        for (auto& s : sessions)
        {
            int id  = s->getId();
            int bps = s->getStreamBitrate();

            // Find matching RTP stats
            uint64_t pkts = 0, bytes = 0;
            for (auto& cs : stats)
                if (cs.clientId == id) { pkts = cs.packetsSent; bytes = cs.bytesSent; break; }

            uint64_t& prev  = prevBytesSent[id];
            uint64_t  delta = bytes >= prev ? bytes - prev : 0;
            prev = bytes;
            uint64_t kbps   = (delta * 8) / 1000; // kilobits/s over the last second

            juce::String row;
            row << "#" << id << "  " << juce::String(s->getRemoteAddress())
                << "  " << bps << " kbps\n"
                << "  pkts: " << (int)pkts
                << "  " << kbps << " kb/s";
            clientRows.add(row);
        }
        clientsBox.updateContent();
    }
}

void MainComponent::saveSession()
{
    auto chooser = std::make_shared<juce::FileChooser>(
        "Save Session", SessionManager::sessionsDirectory(), "*.monithor");

    chooser->launchAsync(
        juce::FileBrowserComponent::saveMode |
        juce::FileBrowserComponent::canSelectFiles,
        [this, chooser](const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file == juce::File{}) return;

            // Ensure .monithor extension
            if (file.getFileExtension().isEmpty())
                file = file.withFileExtension("monithor");

            SessionManager::Session s;
            buildSessionSnapshot(s);
            s.name = file.getFileNameWithoutExtension().toStdString();

            if (SessionManager::save(file, s))
            {
                currentSessionName = file.getFileNameWithoutExtension();
                sessionNameLabel.setText(currentSessionName, juce::dontSendNotification);
                log("Session saved: " + currentSessionName);
            }
            else
            {
                log("ERROR: Could not save session.");
            }
        });
}

void MainComponent::loadSession()
{
    auto chooser = std::make_shared<juce::FileChooser>(
        "Load Session", SessionManager::sessionsDirectory(), "*.monithor");

    chooser->launchAsync(
        juce::FileBrowserComponent::openMode |
        juce::FileBrowserComponent::canSelectFiles,
        [this, chooser](const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file == juce::File{}) return;

            SessionManager::Session s;
            if (!SessionManager::load(file, s))
            {
                log("ERROR: Could not load session.");
                return;
            }

            applySession(s);
            currentSessionName = juce::String(s.name);
            if (currentSessionName.isEmpty())
                currentSessionName = file.getFileNameWithoutExtension();
            sessionNameLabel.setText(currentSessionName, juce::dontSendNotification);
            log("Session loaded: " + currentSessionName);
        });
}

void MainComponent::buildSessionSnapshot(SessionManager::Session& s)
{
    s.version    = 1;
    s.name       = currentSessionName.toStdString();
    s.deviceName = deviceSelector.getText().toStdString();

    int numStrips = audioEngine.getNumChannels();
    s.channelStrips.resize(numStrips);

    for (int i = 0; i < numStrips; ++i)
    {
        auto* strip = audioEngine.getChannelStrip(i);
        if (!strip) continue;

        auto& snap    = s.channelStrips[i];
        snap.index     = i;
        snap.name      = strip->getName();
        snap.inputGain = strip->getInputGain();
        snap.muted     = strip->isMuted();
        snap.enabled   = strip->isEnabled();

        for (int pi = 0; pi < strip->getNumPlugins(); ++pi)
        {
            auto* plugin = strip->getPlugin(pi);
            if (!plugin) continue;

            SessionManager::PluginSnapshot ps;
            ps.format           = plugin->getPluginDescription().pluginFormatName.toStdString();
            ps.name             = plugin->getName().toStdString();
            ps.fileOrIdentifier = plugin->getPluginDescription().fileOrIdentifier.toStdString();
            ps.uniqueId         = plugin->getPluginDescription().uniqueId;

            juce::MemoryBlock state;
            plugin->getStateInformation(state);
            if (state.getSize() > 0)
                ps.stateBase64 = juce::Base64::toBase64(state.getData(), state.getSize()).toStdString();

            snap.plugins.push_back(std::move(ps));
        }
    }

    // Capture default mix from first connected session, or flat defaults
    auto sessions = audioEngine.getSessions();
    if (!sessions.empty())
    {
        auto& session = sessions[0];
        auto& mix     = s.defaultClientMix;

        mix.channels.resize(numStrips);
        for (int i = 0; i < numStrips; ++i)
        {
            mix.channels[i].id     = i;
            mix.channels[i].volume = session->getChannelVolume(i);
            mix.channels[i].pan    = session->getChannelPan(i);
            mix.channels[i].muted  = session->isChannelMuted(i);
        }
        for (int b = 0; b < ClientSession::kNumEQBands; ++b)
            mix.eq[b] = session->getEQBand(b);
        mix.compressor  = session->getCompressor();
        mix.bitrateKbps = session->getStreamBitrate();
    }
}

void MainComponent::applySession(const SessionManager::Session& s)
{
    // Select device by name in the combo box
    for (int i = 0; i < deviceSelector.getNumItems(); ++i)
    {
        if (deviceSelector.getItemText(i) == juce::String(s.deviceName))
        {
            deviceSelector.setSelectedItemIndex(i, juce::dontSendNotification);
            break;
        }
    }

    // Store pending mix for new connections
    audioEngine.setPendingClientMix(s.defaultClientMix);

    // Apply mix to already-connected sessions
    {
        auto sessions = audioEngine.getSessions();
        for (auto& session : sessions)
        {
            const auto& mix = s.defaultClientMix;
            for (const auto& ch : mix.channels)
            {
                session->setChannelVolume(ch.id, ch.volume);
                session->setChannelPan(ch.id, ch.pan);
                session->setChannelMute(ch.id, ch.muted);
            }
            for (int b = 0; b < ClientSession::kNumEQBands; ++b)
                session->setEQBand(b, mix.eq[b]);
            session->setCompressor(mix.compressor);
            session->setStreamBitrate(mix.bitrateKbps);
        }
    }

    // Restore channel strips (only possible while server is running)
    if (!serverRunning) return;

    for (const auto& snap : s.channelStrips)
    {
        auto* strip = audioEngine.getChannelStrip(snap.index);
        if (!strip) continue;

        strip->setName(snap.name);
        strip->setInputGain(snap.inputGain);
        strip->setMuted(snap.muted);
        strip->setEnabled(snap.enabled);

        // Reload plugins
        strip->clearPlugins();
        for (const auto& ps : snap.plugins)
        {
            // Find matching PluginDescription in the known plugin list
            juce::PluginDescription desc;
            bool found = false;
            for (const auto& d : audioEngine.getPluginHost().getPluginList().getTypes())
            {
                if (d.fileOrIdentifier == juce::String(ps.fileOrIdentifier) &&
                    d.uniqueId == ps.uniqueId)
                {
                    desc  = d;
                    found = true;
                    break;
                }
            }
            if (!found)
            {
                log("WARNING: Plugin not found in list: " + juce::String(ps.name));
                continue;
            }

            juce::String err;
            auto plugin = audioEngine.getPluginHost().loadPlugin(
                desc,
                audioEngine.getSampleRate(),
                audioEngine.getBufferSize(),
                err);

            if (!plugin)
            {
                log("WARNING: Could not load plugin: " + juce::String(ps.name) + " — " + err);
                continue;
            }

            // Restore saved state
            if (!ps.stateBase64.empty())
            {
                juce::MemoryOutputStream mos;
                juce::Base64::convertFromBase64(mos, juce::String(ps.stateBase64));
                plugin->setStateInformation(mos.getData(), (int)mos.getDataSize());
            }

            strip->addPlugin(std::move(plugin));
        }
    }

    mixerPanel.rebuild();
}

void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(Colors::Background);

    // Top bar separator (below session row)
    g.setColour(Colors::Border);
    g.drawHorizontalLine(kTopBarH, 0.0f, (float)getWidth());
    // Separator between device row and session row
    g.setColour(Colors::Border.withAlpha(0.5f));
    g.drawHorizontalLine(44, 0.0f, (float)getWidth());

    // Bottom bar separator
    g.drawHorizontalLine(getHeight() - kBottomBarH, 0.0f, (float)getWidth());
}

void MainComponent::resized()
{
    auto area = getLocalBounds();

    // ── Top bar (kTopBarH px = two rows) ──────────────────────────────────────
    auto topArea = area.removeFromTop(kTopBarH);

    // Row 1: device + transport controls
    auto topBar = topArea.removeFromTop(44).reduced(8, 6);
    titleLabel.setBounds(topBar.removeFromLeft(80));
    topBar.removeFromLeft(8);
    deviceLabel.setBounds(topBar.removeFromLeft(56));
    deviceSelector.setBounds(topBar.removeFromLeft(190));
    topBar.removeFromLeft(12);
    startButton.setBounds(topBar.removeFromLeft(64));
    topBar.removeFromLeft(4);
    stopButton.setBounds(topBar.removeFromLeft(64));
    topBar.removeFromLeft(8);
    scanButton.setBounds(topBar.removeFromLeft(90));
    topBar.removeFromLeft(12);
    statusLabel.setBounds(topBar);

    // Row 2: session controls
    auto sessionBar = topArea.reduced(8, 4);
    sessionLabel.setBounds(sessionBar.removeFromLeft(58));
    sessionNameLabel.setBounds(sessionBar.removeFromLeft(200));
    sessionBar.removeFromLeft(8);
    saveButton.setBounds(sessionBar.removeFromLeft(56));
    sessionBar.removeFromLeft(4);
    loadButton.setBounds(sessionBar.removeFromLeft(56));

    // ── Bottom bar (kBottomBarH px) ────────────────────────────────────────────
    auto bottomBar = area.removeFromBottom(kBottomBarH).reduced(8, 4);
    auto clientsArea = bottomBar.removeFromRight(220);
    clientsLabel.setBounds(clientsArea.removeFromTop(18));
    clientsBox.setBounds(clientsArea);
    logBox.setBounds(bottomBar);

    // ── Mixer panel (remaining area) ───────────────────────────────────────────
    mixerPanel.setBounds(area);
}
