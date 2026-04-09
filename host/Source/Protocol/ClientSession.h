#pragma once
#include "Messages.h"
#include <atomic>
#include <string>
#include <vector>
#include <mutex>

// Represents one connected musician's personal state.
class ClientSession
{
public:
    explicit ClientSession(int clientId, int numChannels);

    // ── Mix controls (called from WebSocket thread, read from audio thread) ──
    void setChannelVolume(int channel, float value);
    void setChannelPan(int channel, float value);
    void setChannelMute(int channel, bool muted);

    float getChannelVolume(int channel) const;
    float getChannelPan(int channel) const;
    bool  isChannelMuted(int channel) const;

    // ── EQ (5-band graphic) ───────────────────────────────────────────────────
    void  setEQBand(int band, float gainDb);
    float getEQBand(int band) const;
    static constexpr int kNumEQBands = 5;
    static constexpr float kEQFrequencies[kNumEQBands] = { 80.f, 250.f, 1000.f, 4000.f, 12000.f };

    // ── Compressor ────────────────────────────────────────────────────────────
    void             setCompressor(const CompressorState& s);
    CompressorState  getCompressor() const;

    // ── Stream bitrate ────────────────────────────────────────────────────────
    void setStreamBitrate(int kbps);   // clamped to [90, 192]
    int  getStreamBitrate() const;

    // ── Identity ──────────────────────────────────────────────────────────────
    int         getId() const { return clientId; }
    void        setStreamPort(int port) { streamPort.store(port); }
    int         getStreamPort() const   { return streamPort.load(); }
    void        setRemoteAddress(const std::string& addr) { remoteAddress = addr; }
    std::string getRemoteAddress() const { return remoteAddress; }

    FullStateMessage buildFullState(const std::vector<std::string>& channelNames) const;

private:
    int clientId;
    int numChannels;

    // Per-channel mix (atomic for lock-free audio thread reads)
    std::vector<std::atomic<float>> volumes;
    std::vector<std::atomic<float>> pans;
    std::vector<std::atomic<bool>>  mutes;

    // EQ + compressor use a mutex (changed infrequently)
    mutable std::mutex eqMutex;
    float eqGainDb[kNumEQBands] = {};
    CompressorState compressor;

    std::atomic<int> bitrateKbps { 192 };
    std::atomic<int> streamPort  { 0 };
    std::string      remoteAddress;
};
