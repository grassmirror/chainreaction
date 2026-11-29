#pragma once

#include "Types.h"

namespace Presets
{
Patch breakcoreStarter();
Patch idmLattice();
Patch halfTimeGrind();
Patch dubTechnoDrift();
Patch slowMoSpace();
juce::StringArray names();
Patch byName (const juce::String& name);
}
