#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>
#include <vector>
#include <string>

// Manages plugin scanning and loading (VST2, VST3, AU).
class PluginHost
{
public:
    PluginHost();
    ~PluginHost();

    // ── Plugin scanning ───────────────────────────────────────────────────────
    using ScanCompleteCallback = std::function<void(int numFound)>;
    void scanForPlugins(ScanCompleteCallback callback = nullptr);

    const juce::KnownPluginList& getPluginList() const { return pluginList; }

    // ── Plugin loading ────────────────────────────────────────────────────────
    // Returns nullptr on failure. Caller takes ownership.
    std::unique_ptr<juce::AudioPluginInstance> loadPlugin(
        const juce::PluginDescription& desc,
        double sampleRate,
        int    blockSize,
        juce::String& errorMessage);

    std::unique_ptr<juce::AudioPluginInstance> loadPluginByName(
        const juce::String& name,
        double sampleRate,
        int    blockSize,
        juce::String& errorMessage);

    // ── Persistence ───────────────────────────────────────────────────────────
    void savePluginList(const juce::File& file) const;
    bool loadPluginList(const juce::File& file);

private:
    juce::AudioPluginFormatManager formatManager;
    juce::KnownPluginList          pluginList;

    static juce::FileSearchPath getDefaultSearchPaths();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginHost)
};
