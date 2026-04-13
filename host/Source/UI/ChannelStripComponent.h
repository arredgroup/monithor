#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "../AudioEngine/ChannelStrip.h"
#include "../AudioEngine/PluginHost.h"
#include "PluginChainComponent.h"
#include "AppIcons.h"

// Visual channel strip modelled after Pro Tools Mix Window:
//   CH number label + add-plugin button (top)
//   Insert slot list (PluginChainComponent, 5 rows minimum)
//   Vertical gain fader (left) + segmented VU meter (right)
//   Mute / Solo buttons
//   Editable channel name (bottom)
class ChannelStripComponent : public juce::Component
{
public:
    ChannelStripComponent(ChannelStrip& strip, PluginHost& host,
                          double sampleRate, int blockSize, int channelIndex = 0);

    // Call from MixerPanel timer at ~30fps to refresh VU meter
    void timerTick();

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;

    static constexpr int kWidth = 110;

    // Called when the user clicks the × button to hide this channel
    std::function<void()> onDisableRequested;

private:
    ChannelStrip& channelStrip;
    PluginHost&   pluginHost;
    double        sampleRate;
    int           blockSize;
    int           channelIndex = 0;

    juce::Label          channelNumberLabel;
    juce::Label          nameLabel;
    juce::Slider         gainSlider;
    juce::DrawableButton muteButton    { "mute",    juce::DrawableButton::ImageOnButtonBackground };
    juce::DrawableButton soloButton    { "solo",    juce::DrawableButton::ImageOnButtonBackground };
    juce::DrawableButton addButton     { "add",     juce::DrawableButton::ImageOnButtonBackground };
    juce::DrawableButton disableButton { "disable", juce::DrawableButton::ImageOnButtonBackground };
    PluginChainComponent pluginChain;

    float                lastRmsDb     = -60.0f;
    bool                 clipIndicator = false;
    juce::Rectangle<int> meterArea;
    juce::Rectangle<int> dbScaleArea;

    void drawMeter  (juce::Graphics& g, juce::Rectangle<int> area);
    void drawDBScale(juce::Graphics& g, juce::Rectangle<int> scaleArea,
                                        juce::Rectangle<int> meterRef);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChannelStripComponent)
};
