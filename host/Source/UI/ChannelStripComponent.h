#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "../AudioEngine/ChannelStrip.h"
#include "../AudioEngine/PluginHost.h"
#include "PluginChainComponent.h"

// Visual strip for one audio channel:
//   - Channel name label
//   - VU meter (drawn in paint())
//   - Input gain fader (vertical)
//   - Mute button
//   - Plugin chain list
//   - "Add plugin" button
class ChannelStripComponent : public juce::Component
{
public:
    ChannelStripComponent(ChannelStrip& strip, PluginHost& host,
                          double sampleRate, int blockSize);

    // Call from timer at ~30fps to refresh VU meter
    void timerTick();

    void paint(juce::Graphics&) override;
    void resized() override;

    static constexpr int kWidth = 90;

private:
    ChannelStrip& channelStrip;
    PluginHost&   pluginHost;
    double        sampleRate;
    int           blockSize;

    juce::Label             nameLabel;
    juce::Slider            gainSlider;
    juce::TextButton        muteButton  { "M" };
    juce::TextButton        addButton   { "+" };
    PluginChainComponent    pluginChain;

    float lastRmsDb = -60.0f;

    void drawMeter(juce::Graphics& g, juce::Rectangle<int> area);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChannelStripComponent)
};
