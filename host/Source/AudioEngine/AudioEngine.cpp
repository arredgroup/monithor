#include "AudioEngine.h"

AudioEngine::AudioEngine() = default;
AudioEngine::~AudioEngine() { closeDevice(); }

bool AudioEngine::openDevice(const juce::String& deviceTypeName,
                              const juce::String& inputDeviceName,
                              int sampleRate, int bufferSize)
{
    deviceManager.initialise(32, 0, nullptr, false);

    juce::AudioDeviceManager::AudioDeviceSetup setup;
    deviceManager.getAudioDeviceSetup(setup);
    setup.inputDeviceName  = inputDeviceName;
    setup.outputDeviceName = "";
    setup.sampleRate       = sampleRate;
    setup.bufferSize       = bufferSize;

    auto err = deviceManager.setAudioDeviceSetup(setup, true);
    if (err.isNotEmpty()) return false;

    storedDeviceName = inputDeviceName.toStdString();
    deviceManager.addAudioCallback(this);
    return true;
}

void AudioEngine::closeDevice()
{
    deviceManager.removeAudioCallback(this);
    deviceManager.closeAudioDevice();
}

bool AudioEngine::isRunning() const
{
    return deviceManager.getCurrentAudioDevice() != nullptr;
}

ChannelStrip* AudioEngine::getChannelStrip(int index)
{
    if (index >= 0 && index < (int)channelStrips.size())
        return channelStrips[index].get();
    return nullptr;
}

std::shared_ptr<ClientSession> AudioEngine::addSession(const std::string& remoteAddr, int streamPort)
{
    std::lock_guard<std::mutex> lock(sessionsMutex);
    int id = nextClientId++;
    auto session = std::make_shared<ClientSession>(id, (int)channelStrips.size());
    session->setRemoteAddress(remoteAddr);
    session->setStreamPort(streamPort);

    if (pendingClientMix.has_value())
    {
        const auto& mix = *pendingClientMix;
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

    sessions.push_back(session);
    return session;
}

void AudioEngine::removeSession(int clientId)
{
    std::lock_guard<std::mutex> lock(sessionsMutex);
    sessions.erase(std::remove_if(sessions.begin(), sessions.end(),
        [clientId](const auto& s) { return s->getId() == clientId; }),
        sessions.end());
}

std::vector<std::shared_ptr<ClientSession>> AudioEngine::getSessions() const
{
    std::lock_guard<std::mutex> lock(sessionsMutex);
    return sessions;
}

std::vector<std::string> AudioEngine::getChannelNames() const
{
    std::vector<std::string> names;
    for (auto& strip : channelStrips)
        names.push_back(strip->getName());
    return names;
}

void AudioEngine::audioDeviceAboutToStart(juce::AudioIODevice* device)
{
    currentSampleRate = (int)device->getCurrentSampleRate();
    currentBlockSize  = device->getCurrentBufferSizeSamples();
    int numInputs     = device->getActiveInputChannels().countNumberOfSetBits();

    // Create or resize channel strips
    channelStrips.clear();
    channelBuffers.clear();
    for (int i = 0; i < numInputs; ++i)
    {
        channelStrips.push_back(
            std::make_unique<ChannelStrip>(i, currentSampleRate, currentBlockSize));
        channelBuffers.emplace_back(2, currentBlockSize);
    }

    mixEngine.prepare(numInputs, currentBlockSize);
}

void AudioEngine::audioDeviceStopped()
{
    channelStrips.clear();
    channelBuffers.clear();
}

void AudioEngine::audioDeviceIOCallbackWithContext(
    const float* const* inputChannelData, int numInputChannels,
    float* const* /*outputChannelData*/, int /*numOutputChannels*/,
    int numSamples,
    const juce::AudioIODeviceCallbackContext&)
{
    // 1. Process each input channel through its plugin chain
    for (int ch = 0; ch < (int)channelStrips.size() && ch < numInputChannels; ++ch)
    {
        juce::AudioBuffer<float> inBuf(const_cast<float**>(&inputChannelData[ch]), 1, numSamples);
        channelStrips[ch]->process(inBuf);
    }

    // Collect processed channel outputs
    std::vector<juce::AudioBuffer<float>> processedChannels;
    processedChannels.reserve(channelStrips.size());
    for (auto& strip : channelStrips)
        processedChannels.push_back(strip->getProcessedBuffer());

    // 2. Render personal mixes
    auto currentSessions = getSessions();
    if (!currentSessions.empty())
    {
        mixEngine.renderMixes(processedChannels, currentSessions, numSamples);

        // 3. Notify streaming layer for each client
        if (mixReadyCallback)
        {
            for (int si = 0; si < (int)currentSessions.size(); ++si)
                mixReadyCallback(si, mixEngine.getMixForClient(si), numSamples);
        }
    }
}
