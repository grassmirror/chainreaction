#pragma once

#include "Types.h"
#include <JuceHeader.h>
#include <array>
#include <functional>

/** Six lockable values; each row is a switch plus the value it forces. */
class LockEditor : public juce::Component
{
public:
    LockEditor();

    void setLocks (const LockSet& l);
    LockSet getLocks() const;
    void resized() override;

    std::function<void()> onChange;

    static constexpr int rowHeight = 30;
    static constexpr int numRows = 6;

private:
    struct Row
    {
        juce::ToggleButton toggle;
        juce::Slider slider;
    };
    std::array<Row, numRows> rows;
    void refreshEnablement();
};
