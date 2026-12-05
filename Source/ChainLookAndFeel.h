#pragma once

#include <BinaryData.h>
#include <JuceHeader.h>
#include "Theme.h"

/** Monochrome hardware look: pill sliders with detents, round knobs, quiet buttons.
    Routes every font in the plugin to the embedded JetBrains Mono. */
class ChainLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ChainLookAndFeel()
    {
        regular = juce::Typeface::createSystemTypefaceFor (BinaryData::JetBrainsMonoRegular_ttf,
                                                          (size_t) BinaryData::JetBrainsMonoRegular_ttfSize);
        bold = juce::Typeface::createSystemTypefaceFor (BinaryData::JetBrainsMonoBold_ttf,
                                                       (size_t) BinaryData::JetBrainsMonoBold_ttfSize);
        setDefaultSansSerifTypeface (regular);

        using namespace Theme;
        const juce::Colour clear = juce::Colours::transparentBlack;
        setColour (juce::ResizableWindow::backgroundColourId, juce::Colour (bg));
        setColour (juce::DocumentWindow::textColourId, juce::Colour (textMuted));

        setColour (juce::TextButton::buttonColourId, clear);
        setColour (juce::TextButton::buttonOnColourId, juce::Colour (ink));
        setColour (juce::TextButton::textColourOffId, juce::Colour (textMain));
        setColour (juce::TextButton::textColourOnId, juce::Colour (bg));
        setColour (juce::ToggleButton::textColourId, juce::Colour (textMain));
        setColour (juce::ToggleButton::tickColourId, juce::Colour (ink));

        setColour (juce::ComboBox::backgroundColourId, juce::Colour (well));
        setColour (juce::ComboBox::outlineColourId, juce::Colour (stroke));
        setColour (juce::ComboBox::textColourId, juce::Colour (textMain));
        setColour (juce::ComboBox::arrowColourId, juce::Colour (textMuted));

        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (card));
        setColour (juce::PopupMenu::textColourId, juce::Colour (textMain));
        setColour (juce::PopupMenu::headerTextColourId, juce::Colour (textMuted));
        setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (raised));
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colour (ink));

        setColour (juce::Slider::textBoxTextColourId, juce::Colour (textMain));
        setColour (juce::Slider::textBoxBackgroundColourId, clear);
        setColour (juce::Slider::textBoxOutlineColourId, clear);
        setColour (juce::Slider::textBoxHighlightColourId, juce::Colour (fill));

        setColour (juce::Label::textColourId, juce::Colour (textMain));
        setColour (juce::Label::textWhenEditingColourId, juce::Colour (ink));
        setColour (juce::TextEditor::backgroundColourId, juce::Colour (well));
        setColour (juce::TextEditor::textColourId, juce::Colour (textMain));
        setColour (juce::TextEditor::outlineColourId, juce::Colour (stroke));
        setColour (juce::TextEditor::focusedOutlineColourId, juce::Colour (textMuted));
        setColour (juce::TextEditor::highlightColourId, juce::Colour (fill));
        setColour (juce::CaretComponent::caretColourId, juce::Colour (ink));

        setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (raised));
        setColour (juce::TooltipWindow::textColourId, juce::Colour (textMain));
        setColour (juce::TooltipWindow::outlineColourId, juce::Colour (stroke));
        setColour (juce::ScrollBar::thumbColourId, juce::Colour (detent));
        setColour (juce::AlertWindow::backgroundColourId, juce::Colour (card));
        setColour (juce::AlertWindow::textColourId, juce::Colour (textMain));
        setColour (juce::AlertWindow::outlineColourId, juce::Colour (stroke));
    }

    juce::Typeface::Ptr getTypefaceForFont (const juce::Font& font) override
    {
        return font.isBold() ? bold : regular;
    }

    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override
    {
        return juce::Font (juce::FontOptions (juce::jmin (11.0f, (float) buttonHeight * 0.44f)))
                   .withExtraKerningFactor (0.06f);
    }

    juce::Font getComboBoxFont (juce::ComboBox& box) override
    {
        return juce::FontOptions (juce::jmin (11.0f, (float) box.getHeight() * 0.46f));
    }

    juce::Font getPopupMenuFont() override { return juce::FontOptions (12.0f); }

    juce::Font getLabelFont (juce::Label& label) override { return label.getFont(); }

    //==============================================================================
    /** Where the fill starts: the zero line for bipolar ranges, else the left/bottom end. */
    static double fillOrigin (const juce::Slider& s)
    {
        const auto range = s.getRange();
        return (range.getStart() < 0.0 && range.getEnd() > 0.0) ? 0.0 : range.getStart();
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle style, juce::Slider& slider) override
    {
        if (style != juce::Slider::LinearHorizontal && style != juce::Slider::LinearVertical)
        {
            LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style, slider);
            return;
        }

        using namespace Theme;
        const bool vertical = style == juce::Slider::LinearVertical;
        const bool active = slider.isMouseOverOrDragging() && slider.isEnabled();
        const float alpha = slider.isEnabled() ? 1.0f : 0.4f;
        auto area = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);

        const float thickness = juce::jmin (12.0f, vertical ? area.getWidth() : area.getHeight());
        const float knob = thickness + 4.0f;
        const float lo = juce::jmin (minSliderPos, maxSliderPos) - knob * 0.5f - 1.0f;
        const float hi = juce::jmax (minSliderPos, maxSliderPos) + knob * 0.5f + 1.0f;
        auto track = vertical ? juce::Rectangle<float> (area.getCentreX() - thickness * 0.5f, lo, thickness, hi - lo)
                              : juce::Rectangle<float> (lo, area.getCentreY() - thickness * 0.5f, hi - lo, thickness);
        const float radius = thickness * 0.5f;

        g.setColour (juce::Colour (well).withAlpha (alpha));
        g.fillRoundedRectangle (track, radius);
        g.setColour (juce::Colour (active ? detent : stroke).withAlpha (alpha));
        g.drawRoundedRectangle (track.reduced (0.5f), radius, 1.0f);

        // Detent dots — hardware fader legend.
        constexpr int dots = 9;
        g.setColour (juce::Colour (detent).withAlpha (alpha * 0.9f));
        for (int i = 0; i < dots; ++i)
        {
            const float t = (float) i / (float) (dots - 1);
            const float p = vertical ? juce::jmap (t, maxSliderPos, minSliderPos) : juce::jmap (t, minSliderPos, maxSliderPos);
            const float d = 2.0f;
            if (vertical) g.fillEllipse (track.getCentreX() - d * 0.5f, p - d * 0.5f, d, d);
            else          g.fillEllipse (p - d * 0.5f, track.getCentreY() - d * 0.5f, d, d);
        }

        // Fill bar from the zero line (or start) to the knob.
        const float originPos = (float) slider.getPositionOfValue (fillOrigin (slider));
        const float a = juce::jmin (originPos, sliderPos), b = juce::jmax (originPos, sliderPos);
        if (b - a > 0.5f)
        {
            const float inset = 3.0f;
            auto bar = vertical ? juce::Rectangle<float> (track.getX() + inset, a, thickness - inset * 2.0f, b - a)
                                : juce::Rectangle<float> (a, track.getY() + inset, b - a, thickness - inset * 2.0f);
            g.setColour (juce::Colour (active ? 0xff5c5c63 : fill).withAlpha (alpha));
            g.fillRoundedRectangle (bar, (thickness - inset * 2.0f) * 0.5f);
        }

        auto knobArea = vertical ? juce::Rectangle<float> (knob, knob).withCentre ({ track.getCentreX(), sliderPos })
                                 : juce::Rectangle<float> (knob, knob).withCentre ({ sliderPos, track.getCentreY() });
        g.setColour (juce::Colours::black.withAlpha (0.45f * alpha));
        g.fillEllipse (knobArea.translated (0.0f, 1.0f).expanded (1.0f));
        g.setColour (juce::Colour (ink).withAlpha (alpha));
        g.fillEllipse (knobArea);
    }

    int getSliderThumbRadius (juce::Slider& slider) override
    {
        if (slider.isHorizontal() || slider.isVertical())
            return 10;
        return LookAndFeel_V4::getSliderThumbRadius (slider);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPosProportional,
                           float rotaryStartAngle, float rotaryEndAngle, juce::Slider& slider) override
    {
        using namespace Theme;
        const float alpha = slider.isEnabled() ? 1.0f : 0.4f;
        auto r = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (3.0f);
        const float size = juce::jmin (r.getWidth(), r.getHeight());
        r = r.withSizeKeepingCentre (size, size);
        const auto c = r.getCentre();
        const float ringR = size * 0.5f - 2.0f;

        juce::Path ring;
        ring.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colour (stroke).withAlpha (alpha));
        g.strokePath (ring, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const auto range = slider.getRange();
        const double origin = fillOrigin (slider);
        const float originProp = (float) slider.valueToProportionOfLength (juce::jlimit (range.getStart(), range.getEnd(), origin));
        const float a0 = rotaryStartAngle + originProp * (rotaryEndAngle - rotaryStartAngle);
        const float a1 = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
        if (std::abs (a1 - a0) > 0.01f)
        {
            juce::Path val;
            val.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, juce::jmin (a0, a1), juce::jmax (a0, a1), true);
            g.setColour (juce::Colour (slider.isMouseOverOrDragging() ? inkSoft : 0xff8a8a90).withAlpha (alpha));
            g.strokePath (val, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        const float knobR = ringR - 5.0f;
        g.setColour (juce::Colour (raised).withAlpha (alpha));
        g.fillEllipse (c.x - knobR, c.y - knobR, knobR * 2.0f, knobR * 2.0f);
        const auto tip = c.getPointOnCircumference (knobR - 3.0f, a1);
        g.setColour (juce::Colour (ink).withAlpha (alpha));
        g.fillEllipse (tip.x - 2.0f, tip.y - 2.0f, 4.0f, 4.0f);
    }

    juce::Label* createSliderTextBox (juce::Slider& slider) override
    {
        auto* l = LookAndFeel_V4::createSliderTextBox (slider);
        l->setFont (juce::FontOptions (10.5f));
        l->setJustificationType (juce::Justification::centredRight);
        return l;
    }

    //==============================================================================
    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
                               bool isHighlighted, bool isDown) override
    {
        using namespace Theme;
        auto r = button.getLocalBounds().toFloat().reduced (0.5f);
        const bool segmented = button.isConnectedOnLeft() || button.isConnectedOnRight();
        const float radius = segmented ? juce::jmin (8.0f, r.getHeight() * 0.5f) : r.getHeight() * 0.5f;
        const float alpha = button.isEnabled() ? 1.0f : 0.4f;

        auto base = backgroundColour;
        if (isDown)             base = base.isTransparent() ? juce::Colour (raised) : base.brighter (0.1f);
        else if (isHighlighted) base = base.isTransparent() ? juce::Colour (raised).withAlpha (0.7f) : base.brighter (0.05f);
        g.setColour (base.withMultipliedAlpha (alpha));
        g.fillRoundedRectangle (r, radius);

        if (! segmented && ! button.getToggleState())
        {
            g.setColour (juce::Colour (isHighlighted ? detent : stroke).withAlpha (alpha));
            g.drawRoundedRectangle (r, radius, 1.0f);
        }
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button, bool isHighlighted, bool) override
    {
        using namespace Theme;
        auto r = button.getLocalBounds().toFloat();
        const float alpha = button.isEnabled() ? 1.0f : 0.4f;
        const bool on = button.getToggleState();
        auto sw = r.removeFromLeft (30.0f).withSizeKeepingCentre (26.0f, 14.0f);
        g.setColour (juce::Colour (on ? fill : well).withAlpha (alpha));
        g.fillRoundedRectangle (sw, 7.0f);
        g.setColour (juce::Colour (isHighlighted ? detent : stroke).withAlpha (alpha));
        g.drawRoundedRectangle (sw.reduced (0.5f), 7.0f, 1.0f);
        const float k = 10.0f;
        const float kx = on ? sw.getRight() - k - 2.0f : sw.getX() + 2.0f;
        g.setColour (juce::Colour (on ? ink : textMuted).withAlpha (alpha));
        g.fillEllipse (kx, sw.getCentreY() - k * 0.5f, k, k);

        g.setColour (juce::Colour (on ? textMain : textMuted).withAlpha (alpha));
        g.setFont (juce::FontOptions (11.0f));
        g.drawText (button.getButtonText(), r.withTrimmedLeft (4.0f), juce::Justification::centredLeft);
    }

    void drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box) override
    {
        using namespace Theme;
        auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
        const float alpha = box.isEnabled() ? 1.0f : 0.4f;
        const bool hot = box.isMouseOver (true) || box.isPopupActive();
        const float radius = r.getHeight() * 0.5f;
        g.setColour (box.findColour (juce::ComboBox::backgroundColourId).withMultipliedAlpha (alpha));
        g.fillRoundedRectangle (r, radius);
        g.setColour (juce::Colour (hot ? detent : stroke).withAlpha (alpha));
        g.drawRoundedRectangle (r, radius, 1.0f);

        // Chevron
        const float cx = (float) width - 14.0f, cy = (float) height * 0.5f;
        juce::Path chev;
        chev.startNewSubPath (cx - 3.5f, cy - 1.5f);
        chev.lineTo (cx, cy + 2.0f);
        chev.lineTo (cx + 3.5f, cy - 1.5f);
        g.setColour (juce::Colour (hot ? textMain : textMuted).withAlpha (alpha));
        g.strokePath (chev, juce::PathStrokeType (1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (10, 1, box.getWidth() - 30, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }

    void drawPopupMenuBackground (juce::Graphics& g, int width, int height) override
    {
        using namespace Theme;
        g.fillAll (juce::Colour (card));
        g.setColour (juce::Colour (stroke));
        g.drawRect (0, 0, width, height, 1);
    }

    void drawTooltip (juce::Graphics& g, const juce::String& text, int width, int height) override
    {
        using namespace Theme;
        auto r = juce::Rectangle<float> ((float) width, (float) height);
        g.setColour (juce::Colour (raised));
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (juce::Colour (stroke));
        g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
        g.setColour (juce::Colour (textMain));
        g.setFont (juce::FontOptions (11.0f));
        g.drawFittedText (text, r.reduced (8.0f, 4.0f).toNearestInt(), juce::Justification::centredLeft, 4);
    }

    /** Open editors using this as the app-wide default; the last one to close restores JUCE's. */
    int openEditors = 0;

private:
    juce::Typeface::Ptr regular, bold;
};
