#pragma once

#include <BinaryData.h>
#include <JuceHeader.h>

/** Routes every font in the plugin to the embedded JetBrains Mono. */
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
    }

    juce::Typeface::Ptr getTypefaceForFont (const juce::Font& font) override
    {
        return font.isBold() ? bold : regular;
    }

    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override
    {
        return juce::FontOptions (juce::jmin (11.0f, (float) buttonHeight * 0.46f));
    }

    juce::Font getComboBoxFont (juce::ComboBox& box) override
    {
        return juce::FontOptions (juce::jmin (11.0f, (float) box.getHeight() * 0.46f));
    }

    juce::Font getPopupMenuFont() override { return juce::FontOptions (12.0f); }

    /** Open editors using this as the app-wide default; the last one to close restores JUCE's. */
    int openEditors = 0;

private:
    juce::Typeface::Ptr regular, bold;
};
