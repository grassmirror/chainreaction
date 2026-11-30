#include "SampleWaveform.h"

namespace
{
constexpr juce::uint32 stroke = 0xff252b3a;
constexpr juce::uint32 accent = 0xff3dff9a;
constexpr juce::uint32 accentCool = 0xff5ec8ff;
constexpr juce::uint32 accentWarm = 0xffff6b4a;
constexpr juce::uint32 textMuted = 0xff8b93a7;
}

SampleWaveform::SampleWaveform()
{
    setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
}

void SampleWaveform::setPeaks (std::vector<float> newPeaks, double lengthSeconds)
{
    peaks = std::move (newPeaks);
    lengthSec = lengthSeconds;
    repaint();
}

void SampleWaveform::setRegion (float s, float e, float fi, float fo, bool rev)
{
    start = s;
    end = e;
    fadeIn = fi;
    fadeOut = fo;
    reverse = rev;
    clampRegion();
    repaint();
}

void SampleWaveform::clear()
{
    peaks.clear();
    lengthSec = 0.0;
    start = 0.0f;
    end = 1.0f;
    fadeIn = 0.02f;
    fadeOut = 0.08f;
    reverse = false;
    repaint();
}

void SampleWaveform::clampRegion()
{
    start = juce::jlimit (0.0f, 0.98f, start);
    end = juce::jlimit (start + 0.01f, 1.0f, end);
    fadeIn = juce::jlimit (0.0f, 0.49f, fadeIn);
    fadeOut = juce::jlimit (0.0f, 0.49f, fadeOut);
    if (fadeIn + fadeOut > 0.9f)
    {
        const float scale = 0.9f / (fadeIn + fadeOut);
        fadeIn *= scale;
        fadeOut *= scale;
    }
}

void SampleWaveform::notify()
{
    if (onChange)
        onChange (start, end, fadeIn, fadeOut);
}

float SampleWaveform::xToNorm (float x) const
{
    auto r = getLocalBounds().toFloat().reduced (8.0f, 6.0f);
    if (r.getWidth() < 1.0f) return 0.0f;
    return juce::jlimit (0.0f, 1.0f, (x - r.getX()) / r.getWidth());
}

float SampleWaveform::normToX (float n) const
{
    auto r = getLocalBounds().toFloat().reduced (8.0f, 6.0f);
    return r.getX() + juce::jlimit (0.0f, 1.0f, n) * r.getWidth();
}

SampleWaveform::Handle SampleWaveform::hitHandle (juce::Point<float> p) const
{
    const float sx = normToX (start);
    const float ex = normToX (end);
    const float region = juce::jmax (0.01f, end - start);
    const float fix = normToX (start + fadeIn * region);
    const float fox = normToX (end - fadeOut * region);
    auto near = [&] (float x) { return std::abs (p.x - x) < 7.0f; };

    if (near (sx)) return Handle::start;
    if (near (ex)) return Handle::end;
    if (near (fix) && fadeIn > 0.001f) return Handle::fadeIn;
    if (near (fox) && fadeOut > 0.001f) return Handle::fadeOut;
    if (p.x > sx && p.x < ex) return Handle::region;
    return Handle::none;
}

void SampleWaveform::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0e1118));
    g.fillRoundedRectangle (bounds, 8.0f);
    g.setColour (juce::Colour (stroke));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 8.0f, 1.0f);

    auto plot = bounds.reduced (8.0f, 6.0f);
    if (peaks.empty())
    {
        g.setColour (juce::Colour (textMuted));
        g.setFont (juce::FontOptions (11.0f));
        g.drawText ("Load or drop a sample", plot, juce::Justification::centred);
        return;
    }

    // Dim outside selection.
    const float sx = normToX (start);
    const float ex = normToX (end);
    g.setColour (juce::Colour (0x66000000));
    g.fillRect (plot.getX(), plot.getY(), sx - plot.getX(), plot.getHeight());
    g.fillRect (ex, plot.getY(), plot.getRight() - ex, plot.getHeight());

    // Fade wedges.
    const float region = juce::jmax (0.01f, end - start);
    const float fix = normToX (start + fadeIn * region);
    const float fox = normToX (end - fadeOut * region);
    juce::Path fadeInPath, fadeOutPath;
    fadeInPath.startNewSubPath (sx, plot.getBottom());
    fadeInPath.lineTo (sx, plot.getY());
    fadeInPath.lineTo (fix, plot.getBottom());
    fadeInPath.closeSubPath();
    fadeOutPath.startNewSubPath (ex, plot.getBottom());
    fadeOutPath.lineTo (ex, plot.getY());
    fadeOutPath.lineTo (fox, plot.getBottom());
    fadeOutPath.closeSubPath();
    g.setColour (juce::Colour (accentCool).withAlpha (0.18f));
    g.fillPath (fadeInPath);
    g.fillPath (fadeOutPath);

    // Waveform bars.
    const float mid = plot.getCentreY();
    const int n = (int) peaks.size();
    for (int i = 0; i < n; ++i)
    {
        const float x0 = plot.getX() + plot.getWidth() * ((float) i / (float) n);
        const float x1 = plot.getX() + plot.getWidth() * ((float) (i + 1) / (float) n);
        const float h = peaks[(size_t) i] * (plot.getHeight() * 0.46f);
        const float xn = ((float) i + 0.5f) / (float) n;
        const bool inSel = xn >= start && xn <= end;
        g.setColour (juce::Colour (inSel ? accent : 0xff3a455c).withAlpha (inSel ? 0.85f : 0.45f));
        g.fillRect (x0, mid - h, juce::jmax (1.0f, x1 - x0 - 0.5f), h * 2.0f);
    }

    // Handles.
    auto drawHandle = [&] (float x, juce::Colour c)
    {
        g.setColour (c);
        g.drawLine (x, plot.getY(), x, plot.getBottom(), 1.6f);
        g.fillRoundedRectangle (x - 3.0f, plot.getY() + 2.0f, 6.0f, 10.0f, 2.0f);
    };
    drawHandle (sx, juce::Colour (accent));
    drawHandle (ex, juce::Colour (accent));
    if (fadeIn > 0.001f) drawHandle (fix, juce::Colour (accentCool));
    if (fadeOut > 0.001f) drawHandle (fox, juce::Colour (accentWarm));

    g.setColour (juce::Colour (textMuted));
    g.setFont (juce::FontOptions (9.0f));
    const auto lenText = lengthSec >= 1.0 ? juce::String (lengthSec, 2) + " s"
                                          : juce::String (juce::roundToInt (lengthSec * 1000.0)) + " ms";
    const float selSec = (double) (end - start) * lengthSec;
    const auto selText = selSec >= 1.0 ? juce::String (selSec, 2) + " s"
                                       : juce::String (juce::roundToInt (selSec * 1000.0)) + " ms";
    g.drawText (lenText + "  ·  trim " + selText + (reverse ? "  ·  REV" : ""),
                plot.reduced (2.0f, 0.0f).removeFromBottom (12.0f), juce::Justification::centredLeft);
}

void SampleWaveform::resized() {}

void SampleWaveform::mouseDown (const juce::MouseEvent& e)
{
    drag = hitHandle (e.position);
    if (drag == Handle::region)
        dragGrab = xToNorm (e.position.x) - start;
    else if (drag == Handle::none)
    {
        // Click outside → move nearest edge.
        const float n = xToNorm (e.position.x);
        drag = (std::abs (n - start) < std::abs (n - end)) ? Handle::start : Handle::end;
        mouseDrag (e);
    }
}

void SampleWaveform::mouseDrag (const juce::MouseEvent& e)
{
    if (drag == Handle::none || peaks.empty()) return;
    const float n = xToNorm (e.position.x);
    const float region = juce::jmax (0.01f, end - start);

    switch (drag)
    {
        case Handle::start:
            start = juce::jlimit (0.0f, end - 0.01f, n);
            break;
        case Handle::end:
            end = juce::jlimit (start + 0.01f, 1.0f, n);
            break;
        case Handle::fadeIn:
            fadeIn = juce::jlimit (0.0f, 0.49f, (n - start) / region);
            break;
        case Handle::fadeOut:
            fadeOut = juce::jlimit (0.0f, 0.49f, (end - n) / region);
            break;
        case Handle::region:
        {
            const float w = end - start;
            start = juce::jlimit (0.0f, 1.0f - w, n - dragGrab);
            end = start + w;
            break;
        }
        default: break;
    }
    clampRegion();
    notify();
    repaint();
}

void SampleWaveform::mouseUp (const juce::MouseEvent&)
{
    drag = Handle::none;
}

void SampleWaveform::mouseDoubleClick (const juce::MouseEvent&)
{
    start = 0.0f;
    end = 1.0f;
    fadeIn = 0.01f;
    fadeOut = 0.06f;
    clampRegion();
    notify();
    repaint();
}
