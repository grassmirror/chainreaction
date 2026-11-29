#pragma once

#include "Types.h"

namespace Presets
{
Patch breakcoreStarter();
Patch idmLattice();
Patch halfTimeGrind();
juce::StringArray names();
Patch byName (const juce::String& name);
}
