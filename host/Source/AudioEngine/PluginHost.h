#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>
#include <memory>
#include <vector>

// Manages plugin scanning and loading (VST3, AU).
//
// Plugin scanning is done out-of-process: for each plugin file, a child process
// (this same binary, launched with "--scan-plugin <format> <identifier>") is
// spawned.  If the child crashes, the parent detects it and continues scanning.
// This completely avoids in-process terminate/abort hangs caused by bad plugins.
//
// Each child runs for at most kChildTimeoutSec seconds; hung or crashing
// children are killed via SIGKILL so they cannot deadlock the parent.
class PluginHost
{
public:
    PluginHost();
    ~PluginHost();

    // ── Plugin scanning ───────────────────────────────────────────────────────
    using ScanCompleteCallback  = std::function<void(int numFound)>;
    using ScanProgressCallback  = std::function<void(const juce::String& currentPlugin, int numFound)>;

    void scanForPlugins(ScanCompleteCallback onComplete = nullptr,
                        ScanProgressCallback onProgress = nullptr);

    const juce::KnownPluginList& getPluginList() const { return pluginList; }

    // Remove a plugin from the known list by matching uniqueId + fileOrIdentifier
    void removePlugin(const juce::PluginDescription& desc);

    // In-process single-file import for all available formats.
    // Returns number of new plugins added.
    int importFile(const juce::File& file);

    // ── Plugin loading ────────────────────────────────────────────────────────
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

    // Spawns one child process per plugin file, 20 ms between checks.
    struct Scanner : public juce::Timer
    {
        struct FileEntry { juce::String formatName; juce::String identifier; };

        Scanner(juce::KnownPluginList&,
                juce::AudioPluginFormatManager&,
                juce::FileSearchPath,
                ScanCompleteCallback,
                ScanProgressCallback);

        ~Scanner() override;

        void timerCallback() override;

        juce::KnownPluginList&          pluginList;
        juce::AudioPluginFormatManager& formatManager;
        juce::FileSearchPath            paths;
        ScanCompleteCallback            onComplete;
        ScanProgressCallback            onProgress;

        std::vector<FileEntry>          fileQueue;
        int                             fileIndex   = 0;

        juce::ChildProcess              child;
        bool                            childActive = false;
        juce::Time                      childStart;

        static constexpr double kChildTimeoutSec = 10.0;

        void startNextChild();
        void finishCurrentChild(bool timedOut);

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Scanner)
    };

    std::unique_ptr<Scanner> activeScanner;

    static juce::FileSearchPath getDefaultSearchPaths();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginHost)
};
