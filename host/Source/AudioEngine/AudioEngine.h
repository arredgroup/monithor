#pragma once
#include <juce_audio_devices/juce_audio_devices.h>
#include "ChannelStrip.h"
#include "PluginHost.h"
#include "PersonalMixEngine.h"
#include "../Protocol/ClientSession.h"
#include "../Session/SessionManager.h"
#include <memory>
#include <vector>
#include <mutex>
#include <functional>
#include <optional>

// Top-level audio engine: owns the device, channel strips, mix engine,
// and the list of active client sessions.
class AudioEngine : public juce::AudioIODeviceCallback
{
public:
    AudioEngine();
    ~AudioEngine() override;

    // ── Device management ─────────────────────────────────────────────────────
    bool openDevice(const juce::String& deviceTypeName,
                    const juce::String& inputDeviceName,
                    int sampleRate = 48000,
                    int bufferSize = 256);
    void closeDevice();
    bool isRunning() const;

    juce::AudioDeviceManager& getDeviceManager() { return deviceManager; }
    PluginHost&               getPluginHost()     { return pluginHost; }

    int  getNumChannels()  const { return (int)channelStrips.size(); }
    int  getSampleRate()   const { return currentSampleRate; }
    int  getBufferSize()   const { return currentBlockSize; }
    std::string getDeviceName() const { return storedDeviceName; }

    ChannelStrip* getChannelStrip(int index);

    // ── Pending client mix (applied to each new session on connect) ───────────
    void setPendingClientMix(const ClientMixSnapshot& mix) { pendingClientMix = mix; }
    void clearPendingClientMix()                            { pendingClientMix.reset(); }

    // ── Session management (main thread) ──────────────────────────────────────
    std::shared_ptr<ClientSession> addSession(const std::string& remoteAddr, int streamPort);
    void removeSession(int clientId);
    std::vector<std::shared_ptr<ClientSession>> getSessions() const;

    // ── Channel names ─────────────────────────────────────────────────────────
    std::vector<std::string> getChannelNames() const;

    // ── Callback: called when a new mix buffer is ready for a client ──────────
    using MixReadyCallback = std::function<void(int sessionIndex,
                                                const juce::AudioBuffer<float>& mix,
                                                int numSamples)>;
    void setMixReadyCallback(MixReadyCallback cb) { mixReadyCallback = cb; }

    // ── juce::AudioIODeviceCallback ───────────────────────────────────────────
    void audioDeviceIOCallbackWithContext(
        const float* const* inputChannelData, int numInputChannels,
        float* const* outputChannelData,      int numOutputChannels,
        int numSamples,
        const juce::AudioIODeviceCallbackContext&) override;

    void audioDeviceAboutToStart(juce::AudioIODevice* device) override;
    void audioDeviceStopped() override;

private:
    juce::AudioDeviceManager deviceManager;
    PluginHost               pluginHost;
    PersonalMixEngine        mixEngine;

    std::vector<std::unique_ptr<ChannelStrip>>      channelStrips;
    std::vector<juce::AudioBuffer<float>>           channelBuffers;

    mutable std::mutex                              sessionsMutex;
    std::vector<std::shared_ptr<ClientSession>>     sessions;
    int                                             nextClientId = 1;

    int    currentSampleRate = 48000;
    int    currentBlockSize  = 256;

    std::string                           storedDeviceName;
    std::optional<ClientMixSnapshot>      pendingClientMix;

    MixReadyCallback mixReadyCallback;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioEngine)
};
