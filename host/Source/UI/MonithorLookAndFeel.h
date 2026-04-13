#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "UIColors.h"

// Logic Pro–inspired LookAndFeel for Monithor Host.
// Register globally with juce::LookAndFeel::setDefaultLookAndFeel(&lf)
// in MainComponent's constructor.
class MonithorLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MonithorLookAndFeel();

    // ── Buttons ───────────────────────────────────────────────────────────────
    void drawButtonBackground(juce::Graphics&, juce::Button&,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override;

    void drawButtonText(juce::Graphics&, juce::TextButton&,
                        bool highlighted, bool down) override;

    // ── Sliders ───────────────────────────────────────────────────────────────
    void drawLinearSlider(juce::Graphics&, int x, int y, int w, int h,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;

    void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h,
                           float sliderPosProportional,
                           float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;

    // ── ComboBox ──────────────────────────────────────────────────────────────
    void drawComboBox(juce::Graphics&, int width, int height, bool isDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox&) override;

    void positionComboBoxText(juce::ComboBox&, juce::Label&) override;

    // ── Scrollbar ─────────────────────────────────────────────────────────────
    void drawScrollbar(juce::Graphics&, juce::ScrollBar&, int x, int y,
                        int w, int h, bool isVertical,
                        int thumbStartPosition, int thumbSize,
                        bool isMouseOver, bool isMouseDown) override;
};
