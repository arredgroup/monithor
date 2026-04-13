#include "MonithorLookAndFeel.h"

MonithorLookAndFeel::MonithorLookAndFeel()
{
    // ── Global defaults so widgets inherit palette without per-component setColour ──

    // Labels
    setColour(juce::Label::textColourId,             Colors::TextPrimary);
    setColour(juce::Label::backgroundColourId,        juce::Colours::transparentBlack);

    // TextEditor (log box etc.)
    setColour(juce::TextEditor::backgroundColourId,   Colors::Background);
    setColour(juce::TextEditor::textColourId,         Colors::TextDim);
    setColour(juce::TextEditor::highlightColourId,    Colors::AccentBlue.withAlpha(0.4f));
    setColour(juce::TextEditor::outlineColourId,      Colors::Border);

    // ComboBox
    setColour(juce::ComboBox::backgroundColourId,     Colors::Surface);
    setColour(juce::ComboBox::textColourId,           Colors::TextPrimary);
    setColour(juce::ComboBox::arrowColourId,          Colors::TextDim);
    setColour(juce::ComboBox::outlineColourId,        Colors::Border);
    setColour(juce::PopupMenu::backgroundColourId,    Colors::Surface);
    setColour(juce::PopupMenu::textColourId,          Colors::TextPrimary);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, Colors::SurfaceHigh);

    // Buttons
    setColour(juce::TextButton::buttonColourId,       Colors::Surface);
    setColour(juce::TextButton::buttonOnColourId,     Colors::AccentBlue);
    setColour(juce::TextButton::textColourOffId,      Colors::TextPrimary);
    setColour(juce::TextButton::textColourOnId,       Colors::TextPrimary);

    // Sliders
    setColour(juce::Slider::backgroundColourId,       Colors::Background);
    setColour(juce::Slider::trackColourId,            Colors::FaderTrack);
    setColour(juce::Slider::thumbColourId,            Colors::FaderThumb);

    // ListBox
    setColour(juce::ListBox::backgroundColourId,      Colors::Background);
    setColour(juce::ListBox::textColourId,            Colors::TextPrimary);

    // ScrollBar
    setColour(juce::ScrollBar::thumbColourId,         Colors::SurfaceHigh);
    setColour(juce::ScrollBar::backgroundColourId,    Colors::Background);
}

// ── Buttons ──────────────────────────────────────────────────────────────────

void MonithorLookAndFeel::drawButtonBackground(juce::Graphics& g,
                                                juce::Button& btn,
                                                const juce::Colour& bg,
                                                bool highlighted, bool down)
{
    auto b = btn.getLocalBounds().toFloat().reduced(0.5f);
    constexpr float r = 5.0f;

    juce::Colour base = down       ? bg.darker(0.25f)
                      : highlighted ? bg.brighter(0.15f)
                                    : bg;

    // Subtle top-to-bottom gradient
    g.setGradientFill(juce::ColourGradient(
        base.brighter(0.07f), b.getTopLeft(),
        base.darker(0.07f),   b.getBottomLeft(), false));
    g.fillRoundedRectangle(b, r);

    // 1px border
    g.setColour(down ? Colors::Border.darker(0.1f) : Colors::Border);
    g.drawRoundedRectangle(b, r, 0.8f);
}

void MonithorLookAndFeel::drawButtonText(juce::Graphics& g,
                                          juce::TextButton& btn,
                                          bool /*highlighted*/, bool /*down*/)
{
    auto& lf = btn.getLookAndFeel();
    auto col = btn.getToggleState()
                   ? lf.findColour(juce::TextButton::textColourOnId)
                   : lf.findColour(juce::TextButton::textColourOffId);

    g.setColour(col);
    g.setFont(juce::Font(11.0f));
    g.drawFittedText(btn.getButtonText(),
                     btn.getLocalBounds().reduced(4, 2),
                     juce::Justification::centred, 1);
}

// ── Linear Slider (vertical fader) ───────────────────────────────────────────

void MonithorLookAndFeel::drawLinearSlider(juce::Graphics& g,
                                            int x, int y, int w, int h,
                                            float sliderPos,
                                            float /*minPos*/, float /*maxPos*/,
                                            juce::Slider::SliderStyle style,
                                            juce::Slider& slider)
{
    if (style == juce::Slider::LinearVertical)
    {
        // ── Track ─────────────────────────────────────────────────────────────
        constexpr float trackW = 3.0f;
        float cx = x + w * 0.5f;
        float trackTop    = (float)y + 6.0f;
        float trackBottom = (float)(y + h) - 6.0f;

        // Background track
        g.setColour(Colors::FaderTrack);
        g.fillRoundedRectangle(cx - trackW * 0.5f, trackTop,
                                trackW, trackBottom - trackTop, 1.5f);

        // Filled portion below thumb (accent)
        if (sliderPos < trackBottom)
        {
            g.setColour(Colors::AccentBlue.withAlpha(0.45f));
            g.fillRoundedRectangle(cx - trackW * 0.5f, sliderPos,
                                    trackW, trackBottom - sliderPos, 1.5f);
        }

        // ── Thumb ──────────────────────────────────────────────────────────────
        constexpr float thumbW = 28.0f, thumbH = 9.0f;
        float tx = cx - thumbW * 0.5f;
        float ty = sliderPos - thumbH * 0.5f;

        g.setGradientFill(juce::ColourGradient(
            Colors::FaderThumb.brighter(0.1f), { tx, ty },
            Colors::FaderThumb.darker(0.1f),   { tx, ty + thumbH }, false));
        g.fillRoundedRectangle(tx, ty, thumbW, thumbH, 3.0f);

        g.setColour(Colors::Border);
        g.drawRoundedRectangle(tx + 0.5f, ty + 0.5f, thumbW - 1.0f, thumbH - 1.0f, 3.0f, 0.8f);

        // Center grip line
        g.setColour(Colors::FaderTrack);
        g.drawHorizontalLine((int)(ty + thumbH * 0.5f),
                              tx + 6.0f, tx + thumbW - 6.0f);
    }
    else
    {
        // Fallback for other styles
        LookAndFeel_V4::drawLinearSlider(g, x, y, w, h, sliderPos,
                                          0.0f, 1.0f, style, slider);
    }
}

// ── Rotary Slider (pan knob) ──────────────────────────────────────────────────

void MonithorLookAndFeel::drawRotarySlider(juce::Graphics& g,
                                             int x, int y, int w, int h,
                                             float sliderPos,
                                             float startAngle, float endAngle,
                                             juce::Slider& /*slider*/)
{
    auto bounds = juce::Rectangle<float>(x, y, w, h).reduced(4.0f);
    float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    float cx = bounds.getCentreX();
    float cy = bounds.getCentreY();

    // Outer arc (background)
    juce::Path bgArc;
    bgArc.addCentredArc(cx, cy, radius - 2, radius - 2, 0.0f,
                         startAngle, endAngle, true);
    g.setColour(Colors::FaderTrack);
    g.strokePath(bgArc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved,
                                              juce::PathStrokeType::rounded));

    // Value arc
    float angle = startAngle + sliderPos * (endAngle - startAngle);
    juce::Path valArc;
    valArc.addCentredArc(cx, cy, radius - 2, radius - 2, 0.0f,
                          startAngle, angle, true);
    g.setColour(Colors::AccentBlue);
    g.strokePath(valArc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

    // Center dot
    constexpr float dotR = 4.0f;
    g.setColour(Colors::FaderThumb);
    g.fillEllipse(cx - dotR, cy - dotR, dotR * 2.0f, dotR * 2.0f);

    // Indicator line
    float lineX = cx + (radius - 6.0f) * std::sin(angle);
    float lineY = cy - (radius - 6.0f) * std::cos(angle);
    g.setColour(Colors::Background);
    g.drawLine(cx, cy, lineX, lineY, 1.5f);
}

// ── ComboBox ──────────────────────────────────────────────────────────────────

void MonithorLookAndFeel::drawComboBox(juce::Graphics& g,
                                        int width, int height, bool /*isDown*/,
                                        int /*bx*/, int /*by*/, int /*bw*/, int /*bh*/,
                                        juce::ComboBox& /*box*/)
{
    auto b = juce::Rectangle<float>(0.0f, 0.0f, (float)width, (float)height)
                 .reduced(0.5f);

    g.setColour(Colors::Surface);
    g.fillRoundedRectangle(b, 5.0f);

    g.setColour(Colors::Border);
    g.drawRoundedRectangle(b, 5.0f, 0.8f);

    // Chevron ▾
    constexpr float arrW = 8.0f, arrH = 5.0f;
    float ax = width - 16.0f;
    float ay = (height - arrH) * 0.5f;
    juce::Path arrow;
    arrow.addTriangle(ax, ay, ax + arrW, ay, ax + arrW * 0.5f, ay + arrH);
    g.setColour(Colors::TextDim);
    g.fillPath(arrow);
}

void MonithorLookAndFeel::positionComboBoxText(juce::ComboBox& box, juce::Label& label)
{
    label.setBounds(6, 1, box.getWidth() - 24, box.getHeight() - 2);
    label.setFont(juce::Font(11.0f));
}

// ── Scrollbar ─────────────────────────────────────────────────────────────────

void MonithorLookAndFeel::drawScrollbar(juce::Graphics& g,
                                         juce::ScrollBar& /*bar*/,
                                         int x, int y, int w, int h,
                                         bool /*isVertical*/,
                                         int thumbStart, int thumbSize,
                                         bool isMouseOver, bool /*isMouseDown*/)
{
    // Track
    g.setColour(Colors::Background);
    g.fillRect(x, y, w, h);

    // Thumb
    auto thumb = juce::Rectangle<float>((float)(x + 1),
                                         (float)(y + thumbStart + 1),
                                         (float)(w - 2),
                                         (float)(thumbSize - 2));
    g.setColour(isMouseOver ? Colors::SurfaceHigh.brighter(0.1f) : Colors::SurfaceHigh);
    g.fillRoundedRectangle(thumb, 3.0f);
}
