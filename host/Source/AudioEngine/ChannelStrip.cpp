#include "ChannelStrip.h"

ChannelStrip::ChannelStrip(int idx, double sr, int bs)
    : channelIndex(idx), sampleRate(sr), blockSize(bs),
      channelName("Ch " + std::to_string(idx + 1))
{
    workBuffer.setSize(2, bs);
    processedBuffer.setSize(2, bs);
}

ChannelStrip::~ChannelStrip() = default;

bool ChannelStrip::addPlugin(std::unique_ptr<juce::AudioPluginInstance> plugin)
{
    if (!plugin) return false;
    plugin->prepareToPlay(sampleRate, blockSize);
    plugins.push_back(std::move(plugin));
    return true;
}

void ChannelStrip::removePlugin(int index)
{
    if (index < 0 || index >= (int)plugins.size()) return;

    // Extract the plugin from the chain synchronously so the audio thread
    // no longer sees it, but defer the actual destruction to a background thread.
    //
    // Why: VST3PluginInstanceHeadless::~VST3PluginInstanceHeadless() calls
    // MessageManager::callSync() to run cleanup() on the message thread.
    // When we are already on the message thread (e.g. triggered by a mouse
    // click), callSync() executes inline — and some plugins (ANA2, etc.) then
    // call nanosleep() inside cleanup() while waiting for their own background
    // threads, which themselves need the message thread → deadlock / crash.
    // Destroying from a background thread lets callSync() dispatch cleanup()
    // to the message thread through the normal message queue instead.
    auto plugin = std::move(plugins[index]);
    plugins.erase(plugins.begin() + index);

    // std::function (used by Thread::launch) requires a copyable callable,
    // so release to a raw pointer and delete inside the thread.
    auto* raw = plugin.release();
    juce::Thread::launch([raw] { delete raw; });
}

int ChannelStrip::getNumPlugins() const
{
    return (int)plugins.size();
}

juce::AudioPluginInstance* ChannelStrip::getPlugin(int index)
{
    if (index >= 0 && index < (int)plugins.size())
        return plugins[index].get();
    return nullptr;
}

void ChannelStrip::clearPlugins()
{
    plugins.clear();
}

void ChannelStrip::prepare(double newSampleRate, int newBlockSize)
{
    sampleRate = newSampleRate;
    blockSize  = newBlockSize;
    workBuffer.setSize(2, newBlockSize, false, true, true);
    processedBuffer.setSize(2, newBlockSize, false, true, true);

    for (auto& p : plugins)
        p->prepareToPlay(newSampleRate, newBlockSize);
}

void ChannelStrip::setInputGain(float g)
{
    inputGain.store(std::clamp(g, 0.0f, 4.0f));
}

void ChannelStrip::process(const juce::AudioBuffer<float>& inBuffer)
{
    int numSamples = inBuffer.getNumSamples();

    // Disabled: stop all DSP, output silence
    if (!enabled.load())
    {
        processedBuffer.clear();
        return;
    }

    // Muted: output silence
    if (muted.load())
    {
        processedBuffer.clear();
        return;
    }

    // Copy mono input → stereo work buffer (duplicate to both channels)
    workBuffer.copyFrom(0, 0, inBuffer, 0, 0, numSamples);
    if (inBuffer.getNumChannels() > 1)
        workBuffer.copyFrom(1, 0, inBuffer, 1, 0, numSamples);
    else
        workBuffer.copyFrom(1, 0, inBuffer, 0, 0, numSamples);

    // Apply input gain trim before plugin chain
    workBuffer.applyGain(inputGain.load());

    // Process through each plugin in the chain
    juce::MidiBuffer midiBuffer;
    for (auto& plugin : plugins)
        plugin->processBlock(workBuffer, midiBuffer);

    // Copy result to processedBuffer
    processedBuffer.makeCopyOf(workBuffer);

    // Update RMS atomics so the UI thread can read them without touching the buffer.
    int n = processedBuffer.getNumSamples();
    rmsLeft.store (n > 0 ? processedBuffer.getRMSLevel(0, 0, n) : 0.0f);
    rmsRight.store(n > 0 && processedBuffer.getNumChannels() > 1
                       ? processedBuffer.getRMSLevel(1, 0, n) : rmsLeft.load());
}
