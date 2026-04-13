#pragma once
#include <juce_graphics/juce_graphics.h>

// Centralised Logic Pro–inspired color palette for Monithor Host.
// All UI files should include this header instead of using raw hex literals.
namespace Colors
{
    // ── Backgrounds ───────────────────────────────────────────────────────────
    static const juce::Colour Background  { 0xff1c1c1e }; // macOS dark system bg
    static const juce::Colour Surface     { 0xff2c2c2e }; // elevated panel
    static const juce::Colour SurfaceHigh { 0xff3a3a3c }; // higher elevation / hover
    static const juce::Colour Border      { 0xff48484a }; // subtle border

    // ── Text ──────────────────────────────────────────────────────────────────
    static const juce::Colour TextPrimary { 0xffebebf5 }; // near-white
    static const juce::Colour TextDim     { 0xff8e8e93 }; // secondary label
    static const juce::Colour TextFaint   { 0xff636366 }; // tertiary / placeholder

    // ── Accent ────────────────────────────────────────────────────────────────
    static const juce::Colour AccentBlue   { 0xff4fa3e0 }; // Monithor brand blue
    static const juce::Colour AccentGreen  { 0xff32d74b }; // Apple green (active/running)
    static const juce::Colour AccentRed    { 0xffff453a }; // Apple red (stop/clip)
    static const juce::Colour AccentOrange { 0xffff9f0a }; // Apple orange (mute)
    static const juce::Colour AccentYellow { 0xffffd60a }; // Apple yellow (solo)

    // ── VU Meter ──────────────────────────────────────────────────────────────
    static const juce::Colour MeterGreen  { 0xff32d74b };
    static const juce::Colour MeterYellow { 0xffffd60a };
    static const juce::Colour MeterRed    { 0xffff453a };

    // ── Fader / knob ──────────────────────────────────────────────────────────
    static const juce::Colour FaderTrack { 0xff48484a };
    static const juce::Colour FaderThumb { 0xffd1d1d6 };
}
