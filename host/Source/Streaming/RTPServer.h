#pragma once
#include <juce_core/juce_core.h>
#include "OpusEncoder.h"
#include "../Protocol/ClientSession.h"
#include <vector>
#include <memory>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <atomic>
#include <functional>

// Sends encoded Opus audio to each client over UDP/RTP.
// One UDP socket per client. Runs encoding on a dedicated high-priority thread.
class RTPServer
{
public:
    RTPServer();
    ~RTPServer();

    void start();
    void stop();

    // Per-client streaming telemetry snapshot (safe to call from any thread)
    struct ClientStats
    {
        int      clientId;
        uint64_t packetsSent;
        uint64_t bytesSent;
    };
    std::vector<ClientStats> getAllClientStats() const;

    // Called from audio thread: queues a mix buffer for a specific client.
    // sessionIndex matches the index in AudioEngine::getSessions().
    void pushMix(int sessionIndex,
                 std::shared_ptr<ClientSession> session,
                 const juce::AudioBuffer<float>& buffer,
                 int numSamples);

    // Must be called when sessions change (add/remove).
    void syncSessions(const std::vector<std::shared_ptr<ClientSession>>& sessions);

private:
    struct MixJob
    {
        int                            sessionIndex;
        std::shared_ptr<ClientSession> session;
        juce::AudioBuffer<float>       buffer;
        int                            numSamples;
    };

    struct ClientStreamer
    {
        std::shared_ptr<ClientSession> session;
        std::unique_ptr<ClientOpusEncoder> encoder;
        juce::DatagramSocket           socket;
        uint16_t                       seqNum  = 0;
        uint32_t                       ssrc    = 0;
        uint32_t                       rtpTimestamp = 0;

        // Streaming telemetry (written by encoding thread, read by UI thread)
        std::atomic<uint64_t> packetsSent { 0 };
        std::atomic<uint64_t> bytesSent   { 0 };
    };

    static constexpr int kRTPHeaderSize = 12;

    void encodingThreadFunc();
    void sendRTPPacket(ClientStreamer& streamer,
                       const uint8_t* opusData, int opusBytes);

    std::vector<std::unique_ptr<ClientStreamer>> streamers;
    mutable std::mutex                           streamersMutex;

    std::queue<MixJob>      jobQueue;
    std::mutex              queueMutex;
    std::condition_variable queueCV;
    std::atomic<bool>       running { false };
    std::thread             encodingThread;

    // Accumulation buffer per session (handles sub-frame audio callbacks)
    std::vector<juce::AudioBuffer<float>> accumBuffers;
    std::vector<int>                      accumSamples;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RTPServer)
};
