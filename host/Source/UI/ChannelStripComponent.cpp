#include "ChannelStripComponent.h"
#include "PluginBrowserWindow.h"
#include "UIColors.h"
#include "AppIcons.h"

static constexpr int kInsertRows  = 5;   // always show 5 insert slots
static constexpr int kInsertRowH  = 18;  // px per insert slot row

ChannelStripComponent::ChannelStripComponent(ChannelStrip& strip, PluginHost& host,
                                              double sr, int bs, int idx)
    : channelStrip(strip), pluginHost(host), sampleRate(sr), blockSize(bs),
      channelIndex(idx), pluginChain(strip)
{
    // ── Channel number label ──────────────────────────────────────────────────
    channelNumberLabel.setText("CH " + juce::String::formatted("%02d", idx + 1),
                                juce::dontSendNotification);
    channelNumberLabel.setFont(juce::Font(9.0f, juce::Font::bold));
    channelNumberLabel.setColour(juce::Label::textColourId, Colors::TextFaint);
    channelNumberLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(channelNumberLabel);

    // ── Name label (bottom, editable) ─────────────────────────────────────────
    nameLabel.setText(juce::String(strip.getName()), juce::dontSendNotification);
    nameLabel.setJustificationType(juce::Justification::centred);
    nameLabel.setFont(juce::Font(10.0f, juce::Font::bold));
    nameLabel.setColour(juce::Label::textColourId,       Colors::TextPrimary);
    nameLabel.setColour(juce::Label::backgroundColourId, Colors::Background);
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
    gainSlider.setColour(juce::Slider::trackColourId,      Colors::FaderTrack);
    gainSlider.setColour(juce::Slider::thumbColourId,      Colors::FaderThumb);
    gainSlider.setColour(juce::Slider::backgroundColourId, Colors::Background);
    gainSlider.setTooltip("Input Gain: 0.0 dB");
    gainSlider.onValueChange = [this] {
        float gain = (float)gainSlider.getValue();
        channelStrip.setInputGain(gain);
        gainSlider.setTooltip(juce::String(juce::Decibels::gainToDecibels(gain), 1) + " dB");
    };
    addAndMakeVisible(gainSlider);

    // ── Mute button ───────────────────────────────────────────────────────────
    muteButton.setClickingTogglesState(true);
    muteButton.setColour(juce::DrawableButton::backgroundColourId,   Colors::Surface);
    muteButton.setColour(juce::DrawableButton::backgroundOnColourId, Colors::AccentOrange);
    muteButton.onClick = [this] {
        channelStrip.setMuted(muteButton.getToggleState());
    };
    {
        auto speakerOn  = AppIcons::makeIcon(AppIcons::kSpeakerOn,  Colors::TextPrimary);
        auto speakerOff = AppIcons::makeIcon(AppIcons::kSpeakerOff, juce::Colours::black);
        muteButton.setImages(speakerOn.get(), nullptr, nullptr, nullptr,
                             speakerOff.get());
    }
    addAndMakeVisible(muteButton);

    // ── Solo button (UI only — not wired to audio yet) ────────────────────────
    soloButton.setClickingTogglesState(true);
    soloButton.setColour(juce::DrawableButton::backgroundColourId,   Colors::Surface);
    soloButton.setColour(juce::DrawableButton::backgroundOnColourId, Colors::AccentYellow);
    {
        auto starOff = AppIcons::makeIcon(AppIcons::kStar, Colors::TextDim);
        auto starOn  = AppIcons::makeIcon(AppIcons::kStar, juce::Colours::black);
        soloButton.setImages(starOff.get(), nullptr, nullptr, nullptr, starOn.get());
    }
    addAndMakeVisible(soloButton);

    // ── Add insert button ─────────────────────────────────────────────────────
    addButton.setColour(juce::DrawableButton::backgroundColourId, Colors::Background);
    addButton.onClick = [this] {
        PluginBrowserWindow::show(channelStrip, pluginHost, sampleRate, blockSize);
    };
    {
        auto plus = AppIcons::makeIcon(AppIcons::kPlus, Colors::AccentBlue);
        addButton.setImages(plus.get());
    }
    addAndMakeVisible(addButton);

    // ── Disable button (×) ───────────────────────────────────────────────────
    disableButton.setColour(juce::DrawableButton::backgroundColourId, Colors::Surface);
    {
        auto x = AppIcons::makeIcon(AppIcons::kClose, Colors::TextFaint);
        disableButton.setImages(x.get());
    }
    disableButton.onClick = [this] {
        channelStrip.setEnabled(false);
        if (onDisableRequested) onDisableRequested();
    };
    addAndMakeVisible(disableButton);

    // ── Plugin chain (insert slots) ───────────────────────────────────────────
    addAndMakeVisible(pluginChain);
}

void ChannelStripComponent::timerTick()
{
    // Read atomics written by the audio thread — no buffer access, no data race.
    float rmsL = channelStrip.getRMSLeft();
    float rmsR = channelStrip.getRMSRight();
    float rms  = (rmsL + rmsR) * 0.5f;
    float db   = juce::Decibels::gainToDecibels(rms, -60.0f);

    if (db >= 0.0f)
        clipIndicator = true;

    // Smooth: fast attack, slow release
    if (db > lastRmsDb)
        lastRmsDb = db;
    else
        lastRmsDb = lastRmsDb * 0.85f + db * 0.15f;

    repaint(meterArea);
}

void ChannelStripComponent::paint(juce::Graphics& g)
{
    g.fillAll(Colors::Surface);

    // Subtle top accent strip (Logic-style channel color bar)
    g.setColour(Colors::AccentBlue.withAlpha(0.15f));
    g.fillRect(0, 0, getWidth(), 4);

    // Right separator line
    g.setColour(Colors::Background);
    g.drawLine(getWidth() - 1.0f, 0.0f, getWidth() - 1.0f, (float)getHeight(), 1.0f);

    // Separator below channel number header
    g.setColour(Colors::Background);
    g.drawHorizontalLine(14, 0.0f, (float)getWidth());

    // dB scale ruler
    if (!dbScaleArea.isEmpty())
        drawDBScale(g, dbScaleArea, meterArea);

    // VU meter
    if (!meterArea.isEmpty())
        drawMeter(g, meterArea);

    // 0 dB unity notch on the gain fader
    // slider range is 0.0–4.0; unity (1.0) is 25% of the way from bottom
    if (!gainSlider.getBounds().isEmpty())
    {
        float unityNorm = 1.0f / 4.0f;
        int   unityY    = gainSlider.getY()
                          + (int)((1.0f - unityNorm) * gainSlider.getHeight());
        g.setColour(Colors::TextDim.withAlpha(0.5f));
        g.drawHorizontalLine(unityY,
                              (float)gainSlider.getX(),
                              (float)gainSlider.getRight());
        // Small "0" label to the right of the notch
        g.setFont(juce::Font(7.0f));
        g.setColour(Colors::TextDim.withAlpha(0.5f));
        g.drawText("0", gainSlider.getRight() - 8, unityY - 5, 8, 10,
                   juce::Justification::centred);
    }
}

void ChannelStripComponent::drawMeter(juce::Graphics& g, juce::Rectangle<int> area)
{
    // Background
    g.setColour(Colors::Background);
    g.fillRect(area);

    float norm = juce::jmap(lastRmsDb, -60.0f, 0.0f, 0.0f, 1.0f);
    norm = juce::jlimit(0.0f, 1.0f, norm);

    // Segmented bars: 3px segment, 1px gap
    static constexpr int kClipH = 4;
    int usableH  = area.getHeight() - kClipH - 2;
    int segH     = 3, gap = 1, step = segH + gap;
    int numSegs  = usableH / step;
    int fillSegs = (int)(numSegs * norm);

    // -6dB = top 10%, -18dB = top 30%
    int redThresh    = (int)(numSegs * 0.90f);
    int yellowThresh = (int)(numSegs * 0.70f);

    int baseY = area.getBottom();

    for (int i = 0; i < fillSegs && i < numSegs; ++i)
    {
        int y = baseY - (i + 1) * step;
        if (y < area.getY() + kClipH + 2) break;

        juce::Colour c = (i >= redThresh)    ? Colors::MeterRed
                       : (i >= yellowThresh) ? Colors::MeterYellow
                                             : Colors::MeterGreen;
        g.setColour(c);
        g.fillRect(area.getX(), y, area.getWidth(), segH);
    }

    // Threshold tick lines (subtle white lines at -6 / -18 / -36 dB)
    struct Tick { float norm; };
    for (auto [norm] : std::initializer_list<Tick>{ {0.9f}, {0.7f}, {0.4f} })
    {
        int tickY = baseY - (int)(norm * (numSegs * step));
        if (tickY >= area.getY() + kClipH + 2 && tickY < area.getBottom())
        {
            g.setColour(Colors::TextFaint.withAlpha(0.35f));
            g.drawHorizontalLine(tickY, (float)area.getX(), (float)area.getRight());
        }
    }

    // Clip indicator (top kClipH pixels) — red when clipping, dark when clear
    g.setColour(clipIndicator ? Colors::MeterRed : Colors::SurfaceHigh);
    g.fillRect(area.getX(), area.getY(), area.getWidth(), kClipH);
}

void ChannelStripComponent::drawDBScale(juce::Graphics& g,
                                         juce::Rectangle<int> scaleArea,
                                         juce::Rectangle<int> meterRef)
{
    struct Label { float norm; const char* text; };
    static constexpr Label kLabels[] = {
        { 1.0f,  "0"  },
        { 0.9f,  "-6" },
        { 0.7f, "-18" },
        { 0.4f, "-36" },
        { 0.0f, "-60" },
    };

    // Mirror drawMeter()'s coordinate math exactly so labels align with segments
    static constexpr int kClipH = 4;
    int usableH = meterRef.getHeight() - kClipH - 2;
    int step    = 4; // segH(3) + gap(1)
    int numSegs = usableH / step;
    int baseY   = meterRef.getBottom();

    g.setFont(juce::Font(6.5f));

    for (auto& lbl : kLabels)
    {
        int y = baseY - (int)(lbl.norm * (numSegs * step));
        y = juce::jlimit(scaleArea.getY(), scaleArea.getBottom() - 1, y);

        g.setColour(Colors::Border);
        g.drawHorizontalLine(y, (float)scaleArea.getX(), (float)scaleArea.getRight());

        int labelY = (lbl.norm == 0.0f) ? y - 7 : y + 1;
        g.setColour(Colors::TextFaint);
        g.drawText(lbl.text, scaleArea.getX(), labelY, scaleArea.getWidth(), 8,
                   juce::Justification::centredLeft, false);
    }
}

void ChannelStripComponent::mouseDown(const juce::MouseEvent& e)
{
    // Click on meter resets clip indicator
    if (meterArea.contains(e.getPosition()))
    {
        clipIndicator = false;
        repaint(meterArea);
    }
}

void ChannelStripComponent::resized()
{
    auto area = getLocalBounds().reduced(2, 0);

    // Channel number (top) + add + disable buttons (top-right, same row)
    auto topRow = area.removeFromTop(14);
    disableButton.setBounds(topRow.removeFromRight(12));
    addButton.setBounds(topRow.removeFromRight(12));
    channelNumberLabel.setBounds(topRow);

    // Insert slots section (5 rows fixed)
    pluginChain.setBounds(area.removeFromTop(kInsertRows * kInsertRowH));

    area.removeFromTop(2);  // gap between inserts and fader

    // Name label (bottom)
    nameLabel.setBounds(area.removeFromBottom(16));

    // Mute / Solo buttons above name
    auto btnRow = area.removeFromBottom(20);
    int  btnW   = btnRow.getWidth() / 2;
    muteButton.setBounds(btnRow.removeFromLeft(btnW));
    soloButton.setBounds(btnRow);

    area.removeFromBottom(2);  // gap above buttons

    // Remaining: fader (left) + dB scale (10px) + meter (right ~30%)
    int mW      = juce::jmax(10, area.getWidth() * 30 / 100);
    int scaleW  = 10;
    meterArea   = area.removeFromRight(mW).reduced(2, 4);
    dbScaleArea = area.removeFromRight(scaleW);
    gainSlider.setBounds(area);
}
