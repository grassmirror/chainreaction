#pragma once

#include "Types.h"

namespace Presets
{
juce::StringArray names();
Patch byName (const juce::String& name);
}
