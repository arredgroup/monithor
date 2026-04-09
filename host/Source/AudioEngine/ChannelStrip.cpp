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

    juce::dsp::ProcessSpec spec;
    spec.sampleRate       = sampleRate;
    spec.maximumBlockSize = (juce::uint32)blockSize;
    spec.numChannels      = 2;

    plugin->prepareToPlay(sampleRate, blockSize);
    plugins.push_back(std::move(plugin));
    return true;
}

void ChannelStrip::removePlugin(int index)
{
    if (index >= 0 && index < (int)plugins.size())
        plugins.erase(plugins.begin() + index);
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
}
