#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// A TextButton that draws an SVG icon to the left of its text label.
// The icon colour tracks the button's textColourOffId / textColourOnId.
class IconTextButton : public juce::TextButton
{
public:
    // svgData  — null-terminated SVG source (e.g. AppIcons::kPlay)
    // text     — button label shown to the right of the icon
    IconTextButton(const juce::String& text, const char* svgData);

    void paintButton(juce::Graphics&, bool mouseOver, bool mouseDown) override;

private:
    std::unique_ptr<juce::Drawable> icon;
    juce::Colour                    lastIconColour { juce::Colours::transparentBlack };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(IconTextButton)
};
