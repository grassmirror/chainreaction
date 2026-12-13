#pragma once

#include "Types.h"
#include <vector>

/** Musical step patterns: a style library of role-aware 16-step parts, plus variation and favourites. */
namespace Patterns
{
enum class Style
{
    any = 0,
    fourFloor,
    techno,
    house,
    dubTechno,
    brokenBeat,
    breaks,
    dnb,
    dembow,
    halfTime,
    minimal,
    electro,
    count
};

/** What a lane plays in a groove — decided by its drum kind. */
enum class Role
{
    kick = 0,
    bass,
    snare,
    ghost,
    hat,
    openHat,
    perc,
    texture,
    count
};

juce::StringArray styleNames();
Role roleFor (DrumKind kind);

/** A saved groove: one 16-char part per lane role, in lane order. */
struct Favourite
{
    juce::String name;
    Style style = Style::any;
    std::vector<std::pair<Role, juce::String>> parts;
};

/** Writes musical parts into each lane's steps (velocity + chance only; locks are kept).
    Empty onlyNodeId = every lane. Favourites of the same style sometimes seed the roll.
    Returns the style actually used (resolves Style::any). */
Style generate (std::vector<DrumNode>& nodes, Style style, float variation, juce::Random& rng,
               const juce::String& onlyNodeId, const std::vector<Favourite>& favourites);

/** Small mutations of the current steps — ghosts, pickups, shifts, chance — keeping the backbone. */
void vary (std::vector<DrumNode>& nodes, float amount, juce::Random& rng, const juce::String& onlyNodeId);

Favourite capture (const std::vector<DrumNode>& nodes, Style style, const juce::String& name);
void apply (std::vector<DrumNode>& nodes, const Favourite& fav, const juce::String& onlyNodeId);

juce::File favouritesFile();
std::vector<Favourite> loadFavourites();
void saveFavourites (const std::vector<Favourite>& favs);
} // namespace Patterns
