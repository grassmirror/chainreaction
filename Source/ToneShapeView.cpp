#include "ToneShapeView.h"
#include "Theme.h"
#include <cmath>

namespace
{
using Theme::textMuted;
constexpr float twoPi = juce::MathConstants<float>::twoPi;
}

ToneShapeView::ToneShapeView()
{
    setMouseCursor (juce::MouseCursor::CrosshairCursor);
}

void ToneShapeView::setTone (const DrumTone& t)
{
    tone = t;
    repaint();
}

void ToneShapeView::setKind (DrumKind k)
{
    kind = k;
    repaint();
}

juce::Rectangle<float> ToneShapeView::padBounds() const
{
    auto r = getLocalBounds().toFloat().reduced (6.0f);
    return r.removeFromLeft (r.getWidth() * 0.52f).reduced (2.0f);
}

juce::Rectangle<float> ToneShapeView::sketchBounds() const
{
    auto r = getLocalBounds().toFloat().reduced (6.0f);
    r.removeFromLeft (r.getWidth() * 0.52f);
    return r.reduced (4.0f, 2.0f);
}

void ToneShapeView::notify()
{
    if (onChange) onChange (tone);
}

void ToneShapeView::applyFromPad (juce::Point<float> p)
{
    auto pad = padBounds();
    if (pad.getWidth() < 1.0f || pad.getHeight() < 1.0f) return;
    tone.tone = juce::jlimit (0.0f, 1.0f, (p.x - pad.getX()) / pad.getWidth());
    tone.color = juce::jlimit (0.0f, 1.0f, 1.0f - (p.y - pad.getY()) / pad.getHeight());
    notify();
    repaint();
}

void ToneShapeView::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (juce::Colour (Theme::well));
    g.fillRoundedRectangle (bounds, 12.0f);
    g.setColour (juce::Colour (Theme::hairline));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 12.0f, 1.0f);

    auto pad = padBounds();
    g.setColour (juce::Colour (Theme::card));
    g.fillRoundedRectangle (pad, 10.0f);

    // Dot grid, like fader detents.
    g.setColour (juce::Colour (Theme::detent));
    for (int i = 1; i < 6; ++i)
        for (int j = 1; j < 6; ++j)
        {
            const float x = pad.getX() + pad.getWidth() * (float) i / 6.0f;
            const float y = pad.getY() + pad.getHeight() * (float) j / 6.0f;
            g.fillEllipse (x - 1.0f, y - 1.0f, 2.0f, 2.0f);
        }

    // Cursor: position = tone/color, ring radius = snap.
    const float cx = pad.getX() + tone.tone * pad.getWidth();
    const float cy = pad.getBottom() - tone.color * pad.getHeight();
    const float rad = 9.0f + tone.snap * 10.0f;
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.fillEllipse (cx - rad, cy - rad, rad * 2.0f, rad * 2.0f);
    g.setColour (juce::Colour (Theme::detent));
    g.drawEllipse (cx - rad, cy - rad, rad * 2.0f, rad * 2.0f, 1.0f);
    g.setColour (juce::Colour (Theme::ink));
    g.fillEllipse (cx - 7.0f, cy - 7.0f, 14.0f, 14.0f);

    g.setColour (juce::Colour (textMuted));
    g.setFont (juce::FontOptions (9.0f));
    g.drawText ("Tone →", pad.getX() + 4.0f, pad.getBottom() - 14.0f, 50.0f, 12.0f, juce::Justification::centredLeft);
    g.drawText ("Color", pad.getX() + 4.0f, pad.getY() + 2.0f, 40.0f, 12.0f, juce::Justification::centredLeft);
    g.drawText ("Snap: scroll", pad.getRight() - 70.0f, pad.getBottom() - 14.0f, 66.0f, 12.0f, juce::Justification::centredRight);

    // Synth shape sketch.
    auto sketch = sketchBounds();
    g.setColour (juce::Colour (Theme::hairline));
    g.drawHorizontalLine (juce::roundToInt (sketch.getCentreY()), sketch.getX(), sketch.getRight());

    juce::Path wave;
    constexpr int pts = 64;
    for (int i = 0; i <= pts; ++i)
    {
        const float xn = (float) i / (float) pts;
        const float t = xn * 0.12f; // ~120 ms window
        float y = 0.0f;
        const float toneV = tone.tone;
        const float snap = tone.snap;
        const float color = tone.color;

        switch (kind)
        {
            case DrumKind::kick:
            case DrumKind::sub:
            case DrumKind::tom:
            {
                const float sweep = std::exp (-t * (18.0f + color * 30.0f));
                y = std::sin (xn * twoPi * (2.0f + toneV * 3.0f) * sweep) * std::exp (-t * 12.0f);
                y += (i % 7 == 0 ? snap * 0.35f : 0.0f) * std::exp (-t * 80.0f);
                break;
            }
            case DrumKind::snare:
            case DrumKind::ghostSnare:
            case DrumKind::clap:
            {
                y = std::sin (xn * twoPi * (4.0f + toneV * 4.0f)) * std::exp (-t * 28.0f) * (0.35f + toneV * 0.4f);
                y += ((float) ((i * 37) % 17) / 17.0f - 0.5f) * snap * std::exp (-t * 20.0f);
                break;
            }
            case DrumKind::hat:
            case DrumKind::openhat:
            case DrumKind::crash:
            {
                y = ((float) ((i * 13) % 11) / 11.0f - 0.5f) * (0.5f + snap);
                y *= std::exp (-t * (25.0f - color * 10.0f));
                break;
            }
            case DrumKind::blip:
            {
                const float chirp = std::exp (-t * (40.0f + color * 60.0f));
                y = std::sin (xn * twoPi * (6.0f + toneV * 10.0f) * (1.0f + chirp)) * std::exp (-t * 35.0f);
                y += snap * ((i < 3) ? 0.7f : 0.0f);
                break;
            }
            case DrumKind::texture:
            {
                y = ((float) ((i * 19) % 23) / 23.0f - 0.5f) * (0.25f + color * 0.35f);
                y += std::sin (xn * twoPi * (1.2f + toneV)) * 0.35f * toneV;
                y *= std::exp (-t * 8.0f);
                break;
            }
            case DrumKind::chord:
            {
                const float open = std::exp (-t * (4.0f + (1.0f - color) * 6.0f));
                y = std::sin (xn * twoPi * (2.0f + toneV)) * 0.45f;
                y += std::sin (xn * twoPi * (3.0f + toneV)) * 0.35f;
                y += std::sin (xn * twoPi * (4.5f + color)) * toneV * 0.3f;
                y *= open;
                break;
            }
            default:
            {
                y = std::sin (xn * twoPi * (3.0f + toneV * 5.0f) + snap * std::sin (xn * twoPi * 8.0f))
                    * std::exp (-t * (15.0f + color * 10.0f));
                break;
            }
        }

        const float x = sketch.getX() + xn * sketch.getWidth();
        const float yy = sketch.getCentreY() - y * sketch.getHeight() * 0.42f;
        if (i == 0) wave.startNewSubPath (x, yy);
        else        wave.lineTo (x, yy);
    }

    g.setColour (juce::Colour (Theme::inkSoft));
    g.strokePath (wave, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (juce::Colour (textMuted));
    g.setFont (juce::FontOptions (9.0f));
    g.drawText (drumKindName (kind), sketch.reduced (4.0f), juce::Justification::topLeft);
}

void ToneShapeView::mouseDown (const juce::MouseEvent& e)
{
    if (padBounds().contains (e.position))
    {
        dragging = true;
        applyFromPad (e.position);
    }
}

void ToneShapeView::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging)
        applyFromPad (e.position);
    else if (padBounds().contains (e.position))
    {
        dragging = true;
        applyFromPad (e.position);
    }
}

void ToneShapeView::mouseUp (const juce::MouseEvent&)
{
    dragging = false;
}

void ToneShapeView::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    tone.snap = juce::jlimit (0.0f, 1.0f, tone.snap + wheel.deltaY * 0.08f);
    notify();
    repaint();
}
