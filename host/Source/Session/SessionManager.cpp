#include "SessionManager.h"

// ── Helpers ───────────────────────────────────────────────────────────────────

static std::string toBase64(const juce::MemoryBlock& mb)
{
    return juce::Base64::toBase64(mb.getData(), mb.getSize()).toStdString();
}

static juce::MemoryBlock fromBase64(const std::string& s)
{
    juce::MemoryOutputStream mos;
    juce::Base64::convertFromBase64(mos, juce::String(s));
    return juce::MemoryBlock(mos.getData(), mos.getDataSize());
}

// ── Serialization ─────────────────────────────────────────────────────────────

json SessionManager::toJson(const Session& s)
{
    json j;
    j["version"]    = s.version;
    j["name"]       = s.name;
    j["deviceName"] = s.deviceName;

    json strips = json::array();
    for (const auto& strip : s.channelStrips)
    {
        json js;
        js["index"]     = strip.index;
        js["name"]      = strip.name;
        js["inputGain"] = strip.inputGain;
        js["muted"]     = strip.muted;
        js["enabled"]   = strip.enabled;

        json plugins = json::array();
        for (const auto& p : strip.plugins)
        {
            plugins.push_back({
                { "format",           p.format           },
                { "name",             p.name             },
                { "fileOrIdentifier", p.fileOrIdentifier },
                { "uniqueId",         p.uniqueId         },
                { "stateBase64",      p.stateBase64      },
            });
        }
        js["plugins"] = plugins;
        strips.push_back(js);
    }
    j["channelStrips"] = strips;

    // defaultClientMix
    const auto& mix = s.defaultClientMix;
    json jmix;
    json chans = json::array();
    for (const auto& ch : mix.channels)
        chans.push_back({ {"id", ch.id}, {"name", ch.name},
                          {"volume", ch.volume}, {"pan", ch.pan}, {"muted", ch.muted} });
    jmix["channels"] = chans;

    json eq = json::array();
    for (int i = 0; i < 5; ++i) eq.push_back(mix.eq[i]);
    jmix["eq"] = eq;

    jmix["compressor"] = {
        { "threshold", mix.compressor.threshold },
        { "ratio",     mix.compressor.ratio     },
        { "attack",    mix.compressor.attack    },
        { "release",   mix.compressor.release   },
        { "enabled",   mix.compressor.enabled   },
    };
    jmix["bitrateKbps"] = mix.bitrateKbps;
    j["defaultClientMix"] = jmix;

    return j;
}

SessionManager::Session SessionManager::fromJson(const json& j)
{
    Session s;
    s.version    = j.value("version",    1);
    s.name       = j.value("name",       std::string{});
    s.deviceName = j.value("deviceName", std::string{});

    if (j.contains("channelStrips"))
    {
        for (const auto& js : j["channelStrips"])
        {
            ChannelStripSnapshot strip;
            strip.index     = js.value("index",     0);
            strip.name      = js.value("name",      std::string{});
            strip.inputGain = js.value("inputGain", 1.0f);
            strip.muted     = js.value("muted",     false);
            strip.enabled   = js.value("enabled",   true);

            if (js.contains("plugins"))
            {
                for (const auto& jp : js["plugins"])
                {
                    PluginSnapshot p;
                    p.format           = jp.value("format",           std::string{});
                    p.name             = jp.value("name",             std::string{});
                    p.fileOrIdentifier = jp.value("fileOrIdentifier", std::string{});
                    p.uniqueId         = jp.value("uniqueId",         0);
                    p.stateBase64      = jp.value("stateBase64",      std::string{});
                    strip.plugins.push_back(std::move(p));
                }
            }
            s.channelStrips.push_back(std::move(strip));
        }
    }

    if (j.contains("defaultClientMix"))
    {
        const auto& jmix = j["defaultClientMix"];
        auto& mix = s.defaultClientMix;

        if (jmix.contains("channels"))
        {
            for (const auto& jch : jmix["channels"])
            {
                ChannelState ch;
                ch.id     = jch.value("id",     0);
                ch.name   = jch.value("name",   std::string{});
                ch.volume = jch.value("volume", 1.0f);
                ch.pan    = jch.value("pan",    0.0f);
                ch.muted  = jch.value("muted",  false);
                mix.channels.push_back(ch);
            }
        }

        if (jmix.contains("eq"))
        {
            auto& eq = jmix["eq"];
            for (int i = 0; i < 5 && i < (int)eq.size(); ++i)
                mix.eq[i] = eq[i].get<float>();
        }

        if (jmix.contains("compressor"))
        {
            const auto& jc = jmix["compressor"];
            mix.compressor.threshold = jc.value("threshold", -12.0f);
            mix.compressor.ratio     = jc.value("ratio",      2.0f);
            mix.compressor.attack    = jc.value("attack",     5.0f);
            mix.compressor.release   = jc.value("release",   80.0f);
            mix.compressor.enabled   = jc.value("enabled",  false);
        }

        mix.bitrateKbps = jmix.value("bitrateKbps", 192);
    }

    return s;
}

bool SessionManager::save(const juce::File& file, const Session& s)
{
    try
    {
        auto j = toJson(s);
        file.getParentDirectory().createDirectory();
        return file.replaceWithText(juce::String(j.dump(2)));
    }
    catch (...) { return false; }
}

bool SessionManager::load(const juce::File& file, Session& out)
{
    try
    {
        if (!file.existsAsFile()) return false;
        auto text = file.loadFileAsString().toStdString();
        out = fromJson(json::parse(text));
        return true;
    }
    catch (...) { return false; }
}

juce::File SessionManager::sessionsDirectory()
{
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
               .getChildFile("Monithor/Sessions");
}
