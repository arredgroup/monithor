#include "GhostChannelSlot.h"
#include "UIColors.h"

GhostChannelSlot::GhostChannelSlot(ChannelStrip& strip)
    : channelStrip(strip)
{
    enableButton.setColour(juce::DrawableButton::backgroundColourId, Colors::Background);
    {
        auto play = AppIcons::makeIcon(AppIcons::kPlay, Colors::TextDim);
        enableButton.setImages(play.get());
    }
    enableButton.onClick = [this] {
        channelStrip.setEnabled(true);
        if (onEnableRequested) onEnableRequested();
    };
    addAndMakeVisible(enableButton);
}

void GhostChannelSlot::paint(juce::Graphics& g)
{
    g.fillAll(Colors::Background);

    // Right separator line
    g.setColour(Colors::SurfaceHigh);
    g.drawLine(getWidth() - 1.0f, 0.0f, getWidth() - 1.0f, (float)getHeight(), 1.0f);

    // Channel number drawn vertically in the centre
    int idx = channelStrip.getIndex();
    juce::String label = juce::String::formatted("%02d", idx + 1);

    g.setColour(Colors::TextFaint);
    g.setFont(juce::Font(9.0f, juce::Font::bold));

    // Draw rotated text centred above the enable button
    juce::Graphics::ScopedSaveState ss(g);
    int textH = 40;
    int textY = (getHeight() - 24) / 2 - textH / 2;  // centred in the area above the button
    g.addTransform(juce::AffineTransform::rotation(
        -juce::MathConstants<float>::halfPi,
        (float)(getWidth() / 2),
        (float)(textY + textH / 2)));
    g.drawText(label,
               getWidth() / 2 - textH / 2,
               textY,
               textH, getWidth(),
               juce::Justification::centred);
}

void GhostChannelSlot::resized()
{
    // Enable button at the bottom centre, 20×20
    int btnSize = 20;
    enableButton.setBounds((getWidth() - btnSize) / 2,
                            getHeight() - btnSize - 4,
                            btnSize, btnSize);
}
