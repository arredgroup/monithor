#pragma once
#include <opus/opus.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>
#include <cstdint>

// Encodes one client's stereo mix to Opus frames.
// One instance per client session.
class ClientOpusEncoder
{
public:
    static constexpr int kSampleRate    = 48000;
    static constexpr int kChannels      = 2;
    static constexpr int kFrameSamples  = 480;  // 10ms @ 48kHz
    static constexpr int kMaxPacketSize = 4000; // bytes

    ClientOpusEncoder();
    ~ClientOpusEncoder();

    bool init(int bitrateKbps = 192);
    void setBitrate(int kbps);  // 90–192

    // Encodes numSamples from the buffer into outPacket.
    // Returns number of encoded bytes, or -1 on error.
    // buffer must have exactly kFrameSamples samples (480).
    int encode(const juce::AudioBuffer<float>& buffer,
               uint8_t* outPacket, int maxPacketBytes);

    bool isInitialised() const { return encoder != nullptr; }

private:
    OpusEncoder*         encoder = nullptr;
    std::vector<float>   interleavedPCM;
    int                  currentBitrateKbps = 192;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ClientOpusEncoder)
};
