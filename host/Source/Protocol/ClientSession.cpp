#include "ClientSession.h"
#include <algorithm>

ClientSession::ClientSession(int id, int numCh)
    : clientId(id), numChannels(numCh),
      volumes(numCh), pans(numCh), mutes(numCh)
{
    for (int i = 0; i < numCh; ++i)
    {
        volumes[i].store(1.0f);
        pans[i].store(0.0f);
        mutes[i].store(false);
    }
    for (int b = 0; b < kNumEQBands; ++b)
        eqGainDb[b] = 0.0f;
}

void  ClientSession::setChannelVolume(int ch, float v) { if (ch >= 0 && ch < numChannels) volumes[ch].store(std::clamp(v, 0.0f, 2.0f)); }
void  ClientSession::setChannelPan   (int ch, float v) { if (ch >= 0 && ch < numChannels) pans[ch].store(std::clamp(v, -1.0f, 1.0f)); }
void  ClientSession::setChannelMute  (int ch, bool m)  { if (ch >= 0 && ch < numChannels) mutes[ch].store(m); }
float ClientSession::getChannelVolume(int ch) const     { return (ch >= 0 && ch < numChannels) ? volumes[ch].load() : 0.0f; }
float ClientSession::getChannelPan   (int ch) const     { return (ch >= 0 && ch < numChannels) ? pans[ch].load()    : 0.0f; }
bool  ClientSession::isChannelMuted  (int ch) const     { return (ch >= 0 && ch < numChannels) ? mutes[ch].load()   : false; }

void ClientSession::setEQBand(int band, float gainDb)
{
    if (band < 0 || band >= kNumEQBands) return;
    std::lock_guard<std::mutex> lock(eqMutex);
    eqGainDb[band] = std::clamp(gainDb, -20.0f, 20.0f);
}

float ClientSession::getEQBand(int band) const
{
    if (band < 0 || band >= kNumEQBands) return 0.0f;
    std::lock_guard<std::mutex> lock(eqMutex);
    return eqGainDb[band];
}

void ClientSession::setCompressor(const CompressorState& s)
{
    std::lock_guard<std::mutex> lock(eqMutex);
    compressor = s;
}

CompressorState ClientSession::getCompressor() const
{
    std::lock_guard<std::mutex> lock(eqMutex);
    return compressor;
}

void ClientSession::setStreamBitrate(int kbps)
{
    bitrateKbps.store(std::clamp(kbps, 90, 192));
}

int ClientSession::getStreamBitrate() const
{
    return bitrateKbps.load();
}

FullStateMessage ClientSession::buildFullState(const std::vector<std::string>& channelNames) const
{
    FullStateMessage msg;
    msg.streamPort  = streamPort.load();
    msg.bitrateKbps = bitrateKbps.load();

    for (int i = 0; i < numChannels; ++i)
    {
        ChannelState ch;
        ch.id     = i;
        ch.name   = (i < (int)channelNames.size()) ? channelNames[i] : ("Ch " + std::to_string(i + 1));
        ch.volume = volumes[i].load();
        ch.pan    = pans[i].load();
        ch.muted  = mutes[i].load();
        msg.channels.push_back(ch);
    }

    for (int b = 0; b < kNumEQBands; ++b)
    {
        EQBand band;
        band.band   = b;
        band.freq   = kEQFrequencies[b];
        band.gainDb = getEQBand(b);
        msg.eq.push_back(band);
    }

    msg.compressor = getCompressor();
    return msg;
}
