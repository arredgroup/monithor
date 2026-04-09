#include "ChannelStripComponent.h"
#include "PluginBrowserWindow.h"

ChannelStripComponent::ChannelStripComponent(ChannelStrip& strip, PluginHost& host,
                                              double sr, int bs)
    : channelStrip(strip), pluginHost(host), sampleRate(sr), blockSize(bs),
      pluginChain(strip)
{
    // ── Name label ────────────────────────────────────────────────────────────
    nameLabel.setText(juce::String(strip.getName()), juce::dontSendNotification);
    nameLabel.setJustificationType(juce::Justification::centred);
    nameLabel.setFont(juce::Font(10.5f, juce::Font::bold));
    nameLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    nameLabel.setEditable(false, true);
    nameLabel.onTextChange = [this] {
        channelStrip.setName(nameLabel.getText().toStdString());
    };
    addAndMakeVisible(nameLabel);

    // ── Gain fader ────────────────────────────────────────────────────────────
    gainSlider.setSliderStyle(juce::Slider::LinearVertical);
    gainSlider.setRange(0.0, 4.0, 0.01);
    gainSlider.setValue(1.0, juce::dontSendNotification);
    gainSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    gainSlider.setColour(juce::Slider::trackColourId, juce::Colour(0xff89dceb));
    gainSlider.setColour(juce::Slider::backgroundColourId, juce::Colour(0xff313244));
    gainSlider.setTooltip("Input Gain: " + juce::String(
        juce::Decibels::gainToDecibels(1.0f), 1) + " dB");

    gainSlider.onValueChange = [this] {
        float gain = (float)gainSlider.getValue();
        channelStrip.setInputGain(gain);
        float db = juce::Decibels::gainToDecibels(gain);
        gainSlider.setTooltip(juce::String(db, 1) + " dB");
    };
    addAndMakeVisible(gainSlider);

    // ── Mute button ───────────────────────────────────────────────────────────
    muteButton.setClickingTogglesState(true);
    muteButton.setColour(juce::TextButton::buttonColourId,      juce::Colour(0xff313244));
    muteButton.setColour(juce::TextButton::buttonOnColourId,    juce::Colours::red);
    muteButton.setColour(juce::TextButton::textColourOffId,     juce::Colours::white);
    muteButton.setColour(juce::TextButton::textColourOnId,      juce::Colours::white);
    muteButton.onClick = [this] {
        channelStrip.setMuted(muteButton.getToggleState());
    };
    addAndMakeVisible(muteButton);

    // ── Add plugin button ─────────────────────────────────────────────────────
    addButton.setColour(juce::TextButton::buttonColourId,  juce::Colour(0xff45475a));
    addButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffa6e3a1));
    addButton.onClick = [this] {
        PluginBrowserWindow::show(channelStrip, pluginHost, sampleRate, blockSize);
    };
    addAndMakeVisible(addButton);

    // ── Plugin chain ──────────────────────────────────────────────────────────
    addAndMakeVisible(pluginChain);
}

void ChannelStripComponent::timerTick()
{
    auto& buf = channelStrip.getProcessedBuffer();
    if (buf.getNumSamples() == 0) return;

    float rmsL = buf.getRMSLevel(0, 0, buf.getNumSamples());
    float rmsR = buf.getNumChannels() > 1 ? buf.getRMSLevel(1, 0, buf.getNumSamples()) : rmsL;
    float rms  = (rmsL + rmsR) * 0.5f;
    float db   = juce::Decibels::gainToDecibels(rms, -60.0f);

    // Smooth: fast attack, slow release
    float target = db;
    if (target > lastRmsDb)
        lastRmsDb = target;
    else
        lastRmsDb = lastRmsDb * 0.85f + target * 0.15f;

    repaint(getLocalBounds().removeFromLeft(14));  // only repaint meter area
}

void ChannelStripComponent::paint(juce::Graphics& g)
{
    // Background
    g.fillAll(juce::Colour(0xff1e1e2e));

    // Separator line
    g.setColour(juce::Colour(0xff45475a));
    g.drawLine(getWidth() - 1.0f, 0.0f, getWidth() - 1.0f, (float)getHeight(), 1.0f);

    // VU Meter (left 14px)
    drawMeter(g, getLocalBounds().removeFromLeft(14).reduced(2, 4));
}

void ChannelStripComponent::drawMeter(juce::Graphics& g, juce::Rectangle<int> area)
{
    // Background
    g.setColour(juce::Colour(0xff181825));
    g.fillRect(area);

    float norm = juce::jmap(lastRmsDb, -60.0f, 0.0f, 0.0f, 1.0f);
    norm = juce::jlimit(0.0f, 1.0f, norm);

    int fillH = (int)(area.getHeight() * norm);
    auto fillRect = area.removeFromBottom(fillH);

    juce::Colour meterColor = norm > 0.85f ? juce::Colours::red
                            : norm > 0.65f ? juce::Colour(0xfffab387)
                            : juce::Colour(0xffa6e3a1);
    g.setColour(meterColor);
    g.fillRect(fillRect);

    // 0dB tick mark
    int zeroY = area.getY() + (int)(area.getHeight()); // bottom = 0dB
    g.setColour(juce::Colours::white.withAlpha(0.3f));
    g.drawHorizontalLine(zeroY, (float)area.getX(), (float)area.getRight());
}

void ChannelStripComponent::resized()
{
    auto area = getLocalBounds();
    area.removeFromLeft(14);  // VU meter space
    area = area.reduced(3, 4);

    nameLabel.setBounds(area.removeFromTop(18));
    area.removeFromTop(2);

    muteButton.setBounds(area.removeFromTop(20));
    area.removeFromTop(3);

    // Plugin chain list: variable height, max 4 rows
    int chainH = std::min(pluginChain.getPreferredHeight(), 88);
    pluginChain.setBounds(area.removeFromBottom(chainH));

    addButton.setBounds(area.removeFromBottom(20));
    area.removeFromBottom(3);

    gainSlider.setBounds(area);
}
