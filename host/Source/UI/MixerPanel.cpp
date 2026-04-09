#include "MixerPanel.h"

MixerPanel::MixerPanel(AudioEngine& engine) : audioEngine(engine)
{
    viewport.setViewedComponent(&stripContainer, false);
    viewport.setScrollBarsShown(false, true);  // horizontal scroll only
    viewport.setColour(juce::ScrollBar::thumbColourId, juce::Colour(0xff45475a));
    addAndMakeVisible(viewport);

    startTimerHz(30);
}

MixerPanel::~MixerPanel()
{
    stopTimer();
}

void MixerPanel::rebuild()
{
    strips.clear();
    int numCh = audioEngine.getNumChannels();

    for (int i = 0; i < numCh; ++i)
    {
        auto* strip = audioEngine.getChannelStrip(i);
        if (!strip) continue;

        auto* comp = new ChannelStripComponent(*strip,
                                               audioEngine.getPluginHost(),
                                               audioEngine.getSampleRate(),
                                               audioEngine.getBufferSize());
        strips.add(comp);
        stripContainer.addAndMakeVisible(comp);
    }

    resized();
}

void MixerPanel::timerCallback()
{
    for (auto* strip : strips)
        strip->timerTick();
}

void MixerPanel::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff181825));

    if (strips.isEmpty())
    {
        g.setColour(juce::Colours::white.withAlpha(0.2f));
        g.setFont(14.0f);
        g.drawText("Inicia el servidor para ver los canales",
                   getLocalBounds(), juce::Justification::centred);
    }
}

void MixerPanel::resized()
{
    viewport.setBounds(getLocalBounds());

    int totalWidth  = std::max(strips.size() * ChannelStripComponent::kWidth,
                               getWidth());
    int stripHeight = viewport.getMaximumVisibleHeight();

    stripContainer.setSize(totalWidth, stripHeight);

    for (int i = 0; i < strips.size(); ++i)
        strips[i]->setBounds(i * ChannelStripComponent::kWidth, 0,
                              ChannelStripComponent::kWidth, stripHeight);
}
