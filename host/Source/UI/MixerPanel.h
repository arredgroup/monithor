#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "../AudioEngine/AudioEngine.h"
#include "ChannelStripComponent.h"
#include "GhostChannelSlot.h"

// Horizontal scrollable container of ChannelStripComponents.
// Rebuilt whenever the AudioEngine restarts (channel count may change).
class MixerPanel : public juce::Component,
                   private juce::Timer
{
public:
    explicit MixerPanel(AudioEngine& engine);
    ~MixerPanel() override;

    // Rebuild all strips (call after engine starts and channels are known)
    void rebuild();

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    AudioEngine& audioEngine;

    juce::Viewport                              viewport;
    juce::Component                             stripContainer;
    juce::OwnedArray<juce::Component>            allSlots;

    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MixerPanel)
};
