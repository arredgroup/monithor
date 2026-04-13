#pragma once
#include <nlohmann/json.hpp>
#include <juce_core/juce_core.h>
#include "../Protocol/Messages.h"
#include <string>
#include <vector>

using json = nlohmann::json;

struct SessionManager
{
    // ── Snapshots ─────────────────────────────────────────────────────────────

    struct PluginSnapshot
    {
        std::string format;
        std::string name;
        std::string fileOrIdentifier;
        int         uniqueId    = 0;
        std::string stateBase64; // getStateInformation() encoded as Base64
    };

    struct ChannelStripSnapshot
    {
        int                        index     = 0;
        std::string                name;
        float                      inputGain = 1.0f;
        bool                       muted     = false;
        bool                       enabled   = true;
        std::vector<PluginSnapshot> plugins;
    };

    struct Session
    {
        int                               version    = 1;
        std::string                       name;
        std::string                       deviceName;
        std::vector<ChannelStripSnapshot> channelStrips;
        ClientMixSnapshot                 defaultClientMix;
    };

    // ── Serialization ─────────────────────────────────────────────────────────

    static json    toJson  (const Session& s);
    static Session fromJson(const json& j);

    static bool save(const juce::File& file, const Session& s);
    static bool load(const juce::File& file, Session& out);

    // ── File system ───────────────────────────────────────────────────────────

    static juce::File sessionsDirectory();
};
