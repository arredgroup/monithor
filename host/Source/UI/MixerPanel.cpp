#include "MixerPanel.h"
#include "UIColors.h"

static constexpr int kHeaderH = 20;  // px for the section-label header strip

MixerPanel::MixerPanel(AudioEngine& engine) : audioEngine(engine)
{
    viewport.setViewedComponent(&stripContainer, false);
    viewport.setScrollBarsShown(false, true);  // horizontal scroll only
    viewport.setColour(juce::ScrollBar::thumbColourId, Colors::SurfaceHigh);
    addAndMakeVisible(viewport);

    startTimerHz(30);
}

MixerPanel::~MixerPanel()
{
    stopTimer();
}

void MixerPanel::rebuild()
{
    allSlots.clear();
    int numCh = audioEngine.getNumChannels();

    for (int i = 0; i < numCh; ++i)
    {
        auto* cs = audioEngine.getChannelStrip(i);
        if (!cs) continue;

        if (cs->isEnabled())
        {
            auto* strip = new ChannelStripComponent(*cs,
                                                    audioEngine.getPluginHost(),
                                                    audioEngine.getSampleRate(),
                                                    audioEngine.getBufferSize(),
                                                    i);
            strip->onDisableRequested = [this] { rebuild(); };
            allSlots.add(strip);
            stripContainer.addAndMakeVisible(strip);
        }
        else
        {
            auto* ghost = new GhostChannelSlot(*cs);
            ghost->onEnableRequested = [this] { rebuild(); };
            allSlots.add(ghost);
            stripContainer.addAndMakeVisible(ghost);
        }
    }

    resized();
}

void MixerPanel::timerCallback()
{
    for (auto* slot : allSlots)
        if (auto* strip = dynamic_cast<ChannelStripComponent*>(slot))
            strip->timerTick();
}

void MixerPanel::paint(juce::Graphics& g)
{
    g.fillAll(Colors::Background);

    // Section-label header strip
    auto header = getLocalBounds().removeFromTop(kHeaderH);
    g.setColour(Colors::Surface);
    g.fillRect(header);

    g.setColour(Colors::TextDim);
    g.setFont(juce::Font(8.0f, juce::Font::bold));
    g.drawText("INSERTS                     FADER  CH",
               header.reduced(8, 0), juce::Justification::centredLeft);

    // Empty state message
    if (allSlots.isEmpty())
    {
        g.setColour(Colors::TextFaint);
        g.setFont(14.0f);
        g.drawText("Start the server to see channels",
                   getLocalBounds().withTrimmedTop(kHeaderH),
                   juce::Justification::centred);
    }
}

void MixerPanel::resized()
{
    auto bounds = getLocalBounds();
    bounds.removeFromTop(kHeaderH);
    viewport.setBounds(bounds);

    int stripHeight = viewport.getMaximumVisibleHeight();

    int x = 0;
    for (auto* slot : allSlots)
    {
        int w = (dynamic_cast<GhostChannelSlot*>(slot) != nullptr)
                    ? GhostChannelSlot::kWidth
                    : ChannelStripComponent::kWidth;
        slot->setBounds(x, 0, w, stripHeight);
        x += w;
    }
    int totalWidth = std::max(x, getWidth());
    stripContainer.setSize(totalWidth, stripHeight);
}
