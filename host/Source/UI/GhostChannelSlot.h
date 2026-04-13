#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "../AudioEngine/ChannelStrip.h"
#include "AppIcons.h"

// Slim placeholder shown in the mixer when a channel is disabled.
// Clicking the enable button re-enables the channel and triggers rebuild.
class GhostChannelSlot : public juce::Component
{
public:
    explicit GhostChannelSlot(ChannelStrip& strip);

    void paint(juce::Graphics&) override;
    void resized() override;

    std::function<void()> onEnableRequested;

    static constexpr int kWidth = 28;

private:
    ChannelStrip&        channelStrip;
    juce::DrawableButton enableButton { "enable", juce::DrawableButton::ImageOnButtonBackground };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GhostChannelSlot)
};
