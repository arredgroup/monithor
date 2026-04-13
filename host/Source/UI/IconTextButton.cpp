#include "IconTextButton.h"
#include "AppIcons.h"

IconTextButton::IconTextButton(const juce::String& text, const char* svgData)
    : juce::TextButton(text)
{
    if (svgData)
        if (auto xml = juce::parseXML(svgData))
            icon = juce::Drawable::createFromSVG(*xml);
    // Colour applied lazily in paintButton() on first draw
}

void IconTextButton::paintButton(juce::Graphics& g, bool mouseOver, bool mouseDown)
{
    auto& lf  = getLookAndFeel();
    auto  bg  = findColour(getToggleState() ? juce::TextButton::buttonOnColourId
                                             : juce::TextButton::buttonColourId);
    lf.drawButtonBackground(g, *this, bg, mouseOver, mouseDown);

    auto col = findColour(getToggleState() ? juce::TextButton::textColourOnId
                                           : juce::TextButton::textColourOffId);

    if (icon)
    {
        // Keep drawable colour in sync with current text colour (cheap: skips unless changed)
        if (col != lastIconColour)
        {
            icon->replaceColour(lastIconColour == juce::Colours::transparentBlack
                                    ? juce::Colours::black : lastIconColour,
                                col);
            lastIconColour = col;
        }

        int  sz     = juce::jmin(getWidth(), getHeight()) - 6;
        auto bounds = juce::Rectangle<float>(3.0f, 3.0f, (float)sz, (float)sz);
        icon->drawWithin(g, bounds, juce::RectanglePlacement::centred, 1.0f);
    }

    int leftIndent = icon ? (getHeight() + 2) : 4;
    g.setColour(col);
    g.setFont(juce::Font(11.0f));
    g.drawFittedText(getButtonText(),
                     getLocalBounds().withTrimmedLeft(leftIndent).reduced(0, 2),
                     juce::Justification::centredLeft, 1);
}
