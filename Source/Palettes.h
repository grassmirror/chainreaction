#pragma once

#include "Types.h"

/** Sound/FX/master skins — keep graph, steps, samples, and mode intact. */
namespace Palettes
{
juce::StringArray names();
juce::String description (const juce::String& name);

/** Mutates nodes + settings in place. Returns false if name unknown. */
bool apply (Patch& patch, const juce::String& name);
}
