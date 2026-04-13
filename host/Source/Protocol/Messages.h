#pragma once
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

using json = nlohmann::json;

// ── Outbound: full state sent to client on connect ────────────────────────────

struct EQBand
{
    int    band    = 0;
    float  freq    = 0.0f;
    float  gainDb  = 0.0f;
};

struct CompressorState
{
    float threshold = -12.0f;
    float ratio     = 2.0f;
    float attack    = 5.0f;
    float release   = 80.0f;
    bool  enabled   = false;
};

struct ChannelState
{
    int         id     = 0;
    std::string name;
    float       volume = 1.0f;
    float       pan    = 0.0f;
    bool        muted  = false;
};

struct FullStateMessage
{
    std::vector<ChannelState> channels;
    std::vector<EQBand>       eq;
    CompressorState           compressor;
    int                       streamPort = 0;
    int                       bitrateKbps = 192;

    json toJson() const
    {
        json j;
        j["type"] = "FULL_STATE";
        j["stream_port"] = streamPort;
        j["bitrate_kbps"] = bitrateKbps;

        for (auto& ch : channels)
            j["channels"].push_back({ {"id", ch.id}, {"name", ch.name},
                                      {"volume", ch.volume}, {"pan", ch.pan},
                                      {"muted", ch.muted} });

        for (auto& b : eq)
            j["eq"].push_back({ {"band", b.band}, {"freq", b.freq},
                                {"gain_db", b.gainDb} });

        j["compressor"] = { {"threshold", compressor.threshold},
                             {"ratio",     compressor.ratio},
                             {"attack",    compressor.attack},
                             {"release",   compressor.release},
                             {"enabled",   compressor.enabled} };
        return j;
    }
};

// ── Outbound: periodic RMS level update ──────────────────────────────────────

struct RmsUpdateMessage
{
    std::vector<float> levels; // one per channel, linear RMS 0.0–1.0

    json toJson() const
    {
        json j;
        j["type"]   = "RMS_UPDATE";
        j["levels"] = levels;
        return j;
    }
};

// ── Client mix snapshot (for session save/restore) ───────────────────────────

struct ClientMixSnapshot
{
    std::vector<ChannelState> channels;
    float                     eq[5]       = {};
    CompressorState           compressor;
    int                       bitrateKbps = 192;
};

// ── Inbound commands from mobile clients ──────────────────────────────────────

struct SetChannelVolumeCmd  { int channel; float value; };
struct SetChannelPanCmd     { int channel; float value; };
struct MuteChannelCmd       { int channel; bool muted; };
struct SetEQBandCmd         { int band; float gainDb; };
struct SetCompressorCmd     { float threshold, ratio, attack, release; bool enabled; };
struct SetStreamBitrateCmd  { int kbps; }; // 90–192

inline bool parseCommand(const std::string& raw, json& out)
{
    try { out = json::parse(raw); return out.contains("cmd"); }
    catch (...) { return false; }
}
