#pragma once

#include "Types.h"

/** Monochrome dark hardware look. Colour only appears as muted module tints on the graph. */
namespace Theme
{
constexpr juce::uint32 bg        = 0xff0c0c0d; // window
constexpr juce::uint32 card      = 0xff141416; // panels / cards
constexpr juce::uint32 raised    = 0xff1b1b1e; // hovered / selected surfaces
constexpr juce::uint32 well      = 0xff101012; // insets: tracks, fields, displays
constexpr juce::uint32 stroke    = 0xff26262a; // pill outlines
constexpr juce::uint32 hairline  = 0xff1c1c1f; // grids, dividers
constexpr juce::uint32 detent    = 0xff3a3a3f; // slider dots
constexpr juce::uint32 fill      = 0xff4a4a50; // value fill bar
constexpr juce::uint32 textMain  = 0xffe6e6e8;
constexpr juce::uint32 textMuted = 0xff7d7d83;
constexpr juce::uint32 textFaint = 0xff4c4c52;
constexpr juce::uint32 ink       = 0xfff2f2f2; // knob, active, selected
constexpr juce::uint32 inkSoft   = 0xffb8b8bc; // secondary highlight

// Legacy names so every view shares one palette.
constexpr juce::uint32 accent     = ink;
constexpr juce::uint32 accentCool = inkSoft;
constexpr juce::uint32 accentWarm = 0xffcfcfd2;

constexpr float cardRadius = 14.0f;

/** Muted tint per module type — the only colour in the UI. */
inline juce::Colour kindTint (DrumKind k)
{
    switch (k)
    {
        case DrumKind::kick:       return juce::Colour (0xffb5806f);
        case DrumKind::sub:        return juce::Colour (0xffa0736a);
        case DrumKind::snare:
        case DrumKind::ghostSnare: return juce::Colour (0xffb7a47c);
        case DrumKind::clap:
        case DrumKind::rim:        return juce::Colour (0xffa99a86);
        case DrumKind::hat:
        case DrumKind::openhat:
        case DrumKind::crash:      return juce::Colour (0xff8fa38b);
        case DrumKind::tom:
        case DrumKind::perc:       return juce::Colour (0xff8f9fa8);
        case DrumKind::blip:       return juce::Colour (0xff8a9bb3);
        case DrumKind::texture:    return juce::Colour (0xff9d93ad);
        case DrumKind::chord:      return juce::Colour (0xff8aa6a3);
        case DrumKind::sample:     return juce::Colour (0xffa3a3a8);
        case DrumKind::count:
        default:                   return juce::Colour (textMuted);
    }
}

/** Letter-spaced uppercase caption, like hardware panel legends. */
inline juce::Font caption (float size = 10.0f, bool bold = false)
{
    auto f = juce::FontOptions (size).withStyle (bold ? "Bold" : "Regular");
    return juce::Font (f).withExtraKerningFactor (0.12f);
}

inline void drawCard (juce::Graphics& g, juce::Rectangle<float> r, float radius = cardRadius)
{
    g.setColour (juce::Colour (card));
    g.fillRoundedRectangle (r, radius);
    g.setColour (juce::Colour (hairline));
    g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.0f);
}
} // namespace Theme
