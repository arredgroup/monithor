#include "OpusEncoder.h"
#include <algorithm>
#include <cassert>

ClientOpusEncoder::ClientOpusEncoder()
    : interleavedPCM(kFrameSamples * kChannels)
{}

ClientOpusEncoder::~ClientOpusEncoder()
{
    if (encoder)
    {
        opus_encoder_destroy(encoder);
        encoder = nullptr;
    }
}

bool ClientOpusEncoder::init(int bitrateKbps)
{
    int err = OPUS_OK;
    encoder = opus_encoder_create(kSampleRate, kChannels, OPUS_APPLICATION_AUDIO, &err);
    if (err != OPUS_OK || !encoder) return false;

    currentBitrateKbps = std::clamp(bitrateKbps, 90, 192);
    opus_encoder_ctl(encoder, OPUS_SET_BITRATE(currentBitrateKbps * 1000));

    // Low-latency mode: use CELT only (no SILK), variable bitrate
    opus_encoder_ctl(encoder, OPUS_SET_VBR(1));
    opus_encoder_ctl(encoder, OPUS_SET_VBR_CONSTRAINT(0));
    opus_encoder_ctl(encoder, OPUS_SET_COMPLEXITY(5));       // CPU/quality balance
    opus_encoder_ctl(encoder, OPUS_SET_SIGNAL(OPUS_SIGNAL_MUSIC));

    return true;
}

void ClientOpusEncoder::setBitrate(int kbps)
{
    if (!encoder) return;
    currentBitrateKbps = std::clamp(kbps, 90, 192);
    opus_encoder_ctl(encoder, OPUS_SET_BITRATE(currentBitrateKbps * 1000));
}

int ClientOpusEncoder::encode(const juce::AudioBuffer<float>& buffer,
                               uint8_t* outPacket, int maxPacketBytes)
{
    if (!encoder) return -1;

    int numSamples = std::min(buffer.getNumSamples(), kFrameSamples);
    const float* L = buffer.getReadPointer(0);
    const float* R = buffer.getReadPointer(buffer.getNumChannels() > 1 ? 1 : 0);

    // Interleave L/R for libopus
    for (int i = 0; i < numSamples; ++i)
    {
        interleavedPCM[i * 2]     = L[i];
        interleavedPCM[i * 2 + 1] = R[i];
    }

    return opus_encode_float(encoder, interleavedPCM.data(), numSamples,
                              outPacket, maxPacketBytes);
}
