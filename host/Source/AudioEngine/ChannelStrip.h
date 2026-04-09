#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include <memory>
#include <string>
#include <atomic>

// Represents one input channel: a chain of VST/AU plugins + gain/pan.
class ChannelStrip
{
public:
    ChannelStrip(int channelIndex, double sampleRate, int blockSize);
    ~ChannelStrip();

    // ── Plugin chain (called from main thread) ────────────────────────────────
    bool addPlugin(std::unique_ptr<juce::AudioPluginInstance> plugin);
    void removePlugin(int index);
    int  getNumPlugins() const;
    juce::AudioPluginInstance* getPlugin(int index);

    // ── Audio processing (called from audio thread) ───────────────────────────
    // Processes inBuffer in-place through the plugin chain.
    // Result is stored in processedBuffer (stereo, sampleRate/blockSize).
    void process(const juce::AudioBuffer<float>& inBuffer);

    // Read the processed stereo output (thread-safe after process() returns)
    const juce::AudioBuffer<float>& getProcessedBuffer() const { return processedBuffer; }

    // ── Input gain (applied before plugin chain, called from any thread) ─────
    void  setInputGain(float g);   // clamped [0.0, 4.0]  (+12 dB max)
    float getInputGain() const { return inputGain.load(); }

    // Mute (bypasses input gain entirely)
    void setMuted(bool m)  { muted.store(m); }
    bool isMuted() const   { return muted.load(); }

    // ── Channel metadata ──────────────────────────────────────────────────────
    void        setName(const std::string& name) { channelName = name; }
    std::string getName() const                  { return channelName; }
    int         getIndex() const                 { return channelIndex; }

    void prepare(double newSampleRate, int newBlockSize);

private:
    int    channelIndex;
    double sampleRate;
    int    blockSize;
    std::string channelName;

    // Input trim (applied before plugin chain)
    std::atomic<float> inputGain { 1.0f };
    std::atomic<bool>  muted     { false };

    // Plugin chain (owned)
    std::vector<std::unique_ptr<juce::AudioPluginInstance>> plugins;

    // Working + output buffers
    juce::AudioBuffer<float> workBuffer;
    juce::AudioBuffer<float> processedBuffer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChannelStrip)
};
