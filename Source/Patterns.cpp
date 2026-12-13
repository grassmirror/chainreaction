#include "Patterns.h"
#include <map>

namespace Patterns
{
namespace
{
/** Step legend: X accent · x hit · o ghost · ? maybe (half chance) · . rest */
using Parts = std::vector<const char*>;
using Library = std::map<Role, Parts>;

const Library& library (Style s)
{
    static const std::map<Style, Library> lib = {
        { Style::fourFloor, {
            { Role::kick,    { "X...X...X...X...", "X...X...X...X..o" } },
            { Role::bass,    { "..x...x...x...x.", "..x..x....x..x.." } },
            { Role::snare,   { "....X.......X...", "....X.......X..o" } },
            { Role::ghost,   { "..o.......o..o..", ".......o......o." } },
            { Role::hat,     { "..x...x...x...x.", "x.x.x.x.x.x.x.x.", "xoxoxoxoxoxoxoxo" } },
            { Role::openHat, { "..x...x...x...x.", "......x.......x." } },
            { Role::perc,    { "...x.....x....x.", "x..x..x...x..x..", "..o...?...o...?." } },
            { Role::texture, { "X...............", "X.......?......." } } } },
        { Style::techno, {
            { Role::kick,    { "X...X...X...X...", "X...X...X...X.o.", "X..oX...X...X..." } },
            { Role::bass,    { ".xx..xx..xx..xx.", "..x...x...x...xx", "x.?x..x.?x..x..." } },
            { Role::snare,   { "....X.......X...", "........X.......", "....X.......X.o." } },
            { Role::ghost,   { "...o..o....o..o.", "..o..o....o..o.." } },
            { Role::hat,     { "..X...X...X...X.", "xoxoXoxoxoxoXoxo", "xxxxxxxxxxxxxxxx" } },
            { Role::openHat, { "..x...x...x...x." } },
            { Role::perc,    { "x..x..x..x..x...", "..o..x....o..x..", "...x..x...x..x.." } },
            { Role::texture, { "X...............", "x.......x......." } } } },
        { Style::house, {
            { Role::kick,    { "X...X...X...X...", "X...X...X...X..o" } },
            { Role::bass,    { "..x...x..x.x..x.", "x..x..x...x.x..." } },
            { Role::snare,   { "....X.......X...", "....X.......X.x." } },
            { Role::ghost,   { "......o......o..", "..o.....o...o..." } },
            { Role::hat,     { "..x...x...x...x.", "xox.xox.xox.xox.", "x.x.x.x.x.x.x.x." } },
            { Role::openHat, { "..X...X...X...X." } },
            { Role::perc,    { "...x..x....x..x.", "..x.....x.x....." } },
            { Role::texture, { "X.......X.......", "X..............." } } } },
        { Style::dubTechno, {
            { Role::kick,    { "X...X...X...X...", "X...X...X...X..." } },
            { Role::bass,    { "..x...x...x...x.", "...x......x....." } },
            { Role::snare,   { "....x.......x...", "............x..." } },
            { Role::ghost,   { "..o...o...o...o.", ".o...o...o...o.." } },
            { Role::hat,     { "..x...x...x...x.", "..xo..x...xo..x." } },
            { Role::openHat, { "......x.......x." } },
            { Role::perc,    { "...X......X.....", "..x...x...x...x.", "......X.......X." } },
            { Role::texture, { "X...............", "X.......X......." } } } },
        { Style::brokenBeat, {
            { Role::kick,    { "X.....x...X..x..", "X..x......X.....", "X.....X..x......" } },
            { Role::bass,    { "x.....x.x...x...", "..x..x.....x..x." } },
            { Role::snare,   { "....X..o....X...", "....X.....o.X..o", "....X.......X.o." } },
            { Role::ghost,   { "..o..o.o...o.o..", "o..o...o..o..o.." } },
            { Role::hat,     { "x.xxx.x.x.xxx.x.", "x.x.x.x.x.x.x.x." } },
            { Role::openHat, { "......x.......x.", "...x...........x" } },
            { Role::perc,    { "..x....x..x...x.", "...x..x.......x." } },
            { Role::texture, { "X..............." } } } },
        { Style::breaks, {
            { Role::kick,    { "X.x.......xx....", "X.........X.x...", "X.X.......X....." } },
            { Role::bass,    { "x.x.......x.x...", "x.........x....." } },
            { Role::snare,   { "....X..x.x..X..x", "....X.......X...", "....X..o.o.oX..o" } },
            { Role::ghost,   { "..o....o.o....o.", ".o....o...o..o.." } },
            { Role::hat,     { "x.x.x.x.x.x.x.x.", "xxxxxxxxxxxxxxxx" } },
            { Role::openHat, { "..............x.", "......x........." } },
            { Role::perc,    { "...x.......x....", "..x...x...x..x.." } },
            { Role::texture, { "X..............." } } } },
        { Style::dnb, {
            { Role::kick,    { "X.........X.....", "X.........x.X...", "X......x..X....." } },
            { Role::bass,    { "x.........x.....", "x..x......x..x.." } },
            { Role::snare,   { "....X.......X...", "....X.......X..o", "....X..o....X..." } },
            { Role::ghost,   { ".o...o..o.o...o.", "..o....o..o..o.." } },
            { Role::hat,     { "x.x.x.x.x.x.x.x.", "xxxxxxxxxxxxxxxx", "x.xxx.x.x.xxx.xx" } },
            { Role::openHat, { "......x.......x." } },
            { Role::perc,    { "..x.......x..x..", "...x...x...x...x" } },
            { Role::texture, { "X.......x......." } } } },
        { Style::dembow, {
            { Role::kick,    { "X...X...X...X...", "X...X...X...X..." } },
            { Role::bass,    { "x..x..x.x..x..x.", "x..x....x..x...." } },
            { Role::snare,   { "...X..X....X..X.", "...X..X....X..x." } },
            { Role::ghost,   { "......o.......o.", "..o.......o....." } },
            { Role::hat,     { "x.x.x.x.x.x.x.x.", "..x...x...x...x." } },
            { Role::openHat, { "..............x." } },
            { Role::perc,    { "..x..x....x..x..", "...x..x....x..x." } },
            { Role::texture, { "X..............." } } } },
        { Style::halfTime, {
            { Role::kick,    { "X......x..X.....", "X.....X...x.....", "X..x......X...x." } },
            { Role::bass,    { "X......x..X.....", "X.....X...x....." } },
            { Role::snare,   { "........X.......", "........X......o" } },
            { Role::ghost,   { "......o......o..", "...o.......o...." } },
            { Role::hat,     { "x.x.x.x.x.x.x.x.", "xxxxxxxxxxxxxxxx", "x.x.x.xxx.x.x.xx" } },
            { Role::openHat, { "..............x." } },
            { Role::perc,    { "...x.......x....", "......x.......x." } },
            { Role::texture, { "X..............." } } } },
        { Style::minimal, {
            { Role::kick,    { "X...X...X...X...", "X...X...X...X.o." } },
            { Role::bass,    { "..x....x..x.....", "...x...x...x...x" } },
            { Role::snare,   { "............X...", "....o.......X..." } },
            { Role::ghost,   { "...o.....o.....o", "..o...o.o...o..." } },
            { Role::hat,     { "..x...x...x...x.", "..xo..x...x..ox." } },
            { Role::openHat, { "..........x....." } },
            { Role::perc,    { "...x..x....x....", "x..x..x...x..x.." } },
            { Role::texture, { "X..............." } } } },
        { Style::electro, {
            { Role::kick,    { "X......X..X.....", "X.....x...X..x..", "X......x..x....." } },
            { Role::bass,    { "x..x..x.x..x.x..", "x.....x.x.....x." } },
            { Role::snare,   { "....X.......X...", "....X.......X..x" } },
            { Role::ghost,   { "..o.......o.....", "......o.....o..." } },
            { Role::hat,     { "x.x.x.x.x.x.x.x.", "xxxxxxxxxxxxxxxx" } },
            { Role::openHat, { "......x.......x." } },
            { Role::perc,    { "..x..x.x..x..x..", "x..x..x..x..x.x." } },
            { Role::texture, { "X..............." } } } },
    };
    return lib.at (s);
}

/** Positions that carry the groove for a role; variation never removes or moves them. */
bool isAnchor (Role role, int step, float velocity)
{
    if (role == Role::kick)  return velocity >= 0.9f || step % 4 == 0;
    if (role == Role::snare) return velocity >= 0.9f;
    return false;
}

std::array<SeqStep, lockSteps> parse (const juce::String& part, const std::array<SeqStep, lockSteps>& keepLocks)
{
    std::array<SeqStep, lockSteps> out = keepLocks;
    for (int i = 0; i < lockSteps; ++i)
    {
        const auto c = i < part.length() ? part[i] : '.';
        auto& s = out[(size_t) i];
        s.chance = 1.0f;
        switch (c)
        {
            case 'X': s.velocity = 1.0f;  break;
            case 'x': s.velocity = 0.78f; break;
            case 'o': s.velocity = 0.4f;  break;
            case '?': s.velocity = 0.7f; s.chance = 0.5f; break;
            default:  s.velocity = 0.0f;  break;
        }
    }
    return out;
}

juce::String encode (const std::array<SeqStep, lockSteps>& steps, int length)
{
    juce::String s;
    for (int i = 0; i < lockSteps; ++i)
    {
        const auto& st = steps[(size_t) i];
        if (i >= length || ! st.active()) s << '.';
        else if (st.chance < 0.75f)       s << '?';
        else if (st.velocity >= 0.9f)     s << 'X';
        else if (st.velocity >= 0.6f)     s << 'x';
        else                              s << 'o';
    }
    return s;
}

bool ghostFriendly (Role r)
{
    return r == Role::ghost || r == Role::hat || r == Role::perc || r == Role::snare;
}

void varySteps (std::array<SeqStep, lockSteps>& steps, Role role, float amount, juce::Random& rng)
{
    const float a = juce::jlimit (0.0f, 1.0f, amount);
    if (a <= 0.001f)
        return;

    // Shift a hit by one step now and then (never the anchors).
    for (int i = 0; i < lockSteps; ++i)
    {
        auto& s = steps[(size_t) i];
        if (! s.active() || isAnchor (role, i, s.velocity) || rng.nextFloat() > a * 0.18f)
            continue;
        const int j = (i + (rng.nextBool() ? 1 : lockSteps - 1)) % lockSteps;
        if (! steps[(size_t) j].active())
        {
            steps[(size_t) j].velocity = s.velocity;
            steps[(size_t) j].chance = s.chance;
            s.velocity = 0.0f;
        }
    }

    for (int i = 0; i < lockSteps; ++i)
    {
        auto& s = steps[(size_t) i];
        if (s.active())
        {
            const bool anchor = isAnchor (role, i, s.velocity);
            if (! anchor && rng.nextFloat() < a * 0.12f)
            {
                s.velocity = 0.0f;
                continue;
            }
            if (! anchor && rng.nextFloat() < a * 0.22f)
                s.chance = 0.55f + rng.nextFloat() * 0.35f;
            s.velocity = juce::jlimit (0.2f, 1.0f, s.velocity + (rng.nextFloat() - 0.5f) * 0.16f * (0.5f + a));
        }
        else if (ghostFriendly (role) && rng.nextFloat() < a * (role == Role::ghost ? 0.22f : 0.1f))
        {
            s.velocity = 0.28f + rng.nextFloat() * 0.18f;
            s.chance = rng.nextFloat() < 0.5f ? 1.0f : 0.7f;
        }
    }

    // Pickup into the next bar.
    if ((role == Role::snare || role == Role::perc || role == Role::kick) && rng.nextFloat() < a * 0.35f)
    {
        const int at = rng.nextBool() ? lockSteps - 1 : lockSteps - 2;
        auto& s = steps[(size_t) at];
        if (! s.active())
        {
            s.velocity = role == Role::kick ? 0.55f : 0.45f;
            s.chance = 1.0f;
        }
    }
}

Style pickStyle (Style s, juce::Random& rng)
{
    if (s != Style::any)
        return s;
    return (Style) (1 + rng.nextInt ((int) Style::count - 1));
}
} // namespace

juce::StringArray styleNames()
{
    return { "Any style", "Four on the floor", "Techno", "House", "Dub techno", "Broken beat",
             "Breaks", "Drum & bass", "Dembow", "Half-time / trap", "Minimal", "Electro" };
}

Role roleFor (DrumKind kind)
{
    switch (kind)
    {
        case DrumKind::kick:       return Role::kick;
        case DrumKind::sub:        return Role::bass;
        case DrumKind::snare:
        case DrumKind::clap:       return Role::snare;
        case DrumKind::ghostSnare:
        case DrumKind::rim:        return Role::ghost;
        case DrumKind::hat:        return Role::hat;
        case DrumKind::openhat:
        case DrumKind::crash:      return Role::openHat;
        case DrumKind::texture:    return Role::texture;
        case DrumKind::tom:
        case DrumKind::perc:
        case DrumKind::blip:
        case DrumKind::chord:
        case DrumKind::sample:
        case DrumKind::count:
        default:                   return Role::perc;
    }
}

Style generate (std::vector<DrumNode>& nodes, Style style, float variation, juce::Random& rng,
                const juce::String& onlyNodeId, const std::vector<Favourite>& favourites)
{
    const Style s = pickStyle (style, rng);
    const auto& lib = library (s);

    // Now and then, start from a liked groove of this style instead of the stock parts.
    const Favourite* seed = nullptr;
    {
        std::vector<const Favourite*> matching;
        for (const auto& f : favourites)
            if (f.style == s || style == Style::any)
                matching.push_back (&f);
        if (! matching.empty() && rng.nextFloat() < 0.35f)
            seed = matching[(size_t) rng.nextInt ((int) matching.size())];
    }

    std::map<Role, int> seen;           // lanes per role so far
    std::map<Role, int> firstPick;      // template the first lane of each role used
    for (auto& n : nodes)
    {
        const Role role = roleFor (n.kind);
        const int k = seen[role]++;
        if (onlyNodeId.isNotEmpty() && n.id != onlyNodeId)
            continue;

        juce::String part;
        if (seed != nullptr)
        {
            int found = 0;
            for (const auto& [r, p] : seed->parts)
                if (r == role && found++ == k) { part = p; break; }
        }

        if (part.isEmpty())
        {
            const auto it = lib.find (role);
            const Parts& options = it != lib.end() ? it->second : lib.at (Role::perc);
            int pick = rng.nextInt ((int) options.size());
            // Doubled roles (two hats, two percs) take a different part so they interlock.
            if (k > 0 && options.size() > 1 && firstPick.count (role) && pick == firstPick[role])
                pick = (pick + 1) % (int) options.size();
            if (k == 0)
                firstPick[role] = pick;
            part = options[(size_t) pick];
        }

        n.seqSteps = parse (part, n.seqSteps);
        n.seqLength = lockSteps;
        varySteps (n.seqSteps, role, variation, rng);
    }
    return seed != nullptr && seed->style != Style::any ? seed->style : s;
}

void vary (std::vector<DrumNode>& nodes, float amount, juce::Random& rng, const juce::String& onlyNodeId)
{
    for (auto& n : nodes)
        if (onlyNodeId.isEmpty() || n.id == onlyNodeId)
            varySteps (n.seqSteps, roleFor (n.kind), amount, rng);
}

Favourite capture (const std::vector<DrumNode>& nodes, Style style, const juce::String& name)
{
    Favourite f;
    f.name = name;
    f.style = style;
    for (const auto& n : nodes)
        f.parts.push_back ({ roleFor (n.kind), encode (n.seqSteps, n.seqLength) });
    return f;
}

void apply (std::vector<DrumNode>& nodes, const Favourite& fav, const juce::String& onlyNodeId)
{
    std::map<Role, int> seen;
    for (auto& n : nodes)
    {
        const Role role = roleFor (n.kind);
        const int k = seen[role]++;
        if (onlyNodeId.isNotEmpty() && n.id != onlyNodeId)
            continue;

        // Same role, same order; fall back to the role's first part.
        juce::String part, first;
        int found = 0;
        for (const auto& [r, p] : fav.parts)
        {
            if (r != role) continue;
            if (first.isEmpty()) first = p;
            if (found++ == k) { part = p; break; }
        }
        if (part.isEmpty()) part = first;
        if (part.isEmpty()) continue;

        n.seqSteps = parse (part, n.seqSteps);
        n.seqLength = lockSteps;
    }
}

juce::File favouritesFile()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
               .getChildFile ("Refractor")
               .getChildFile ("Pattern Favourites.xml");
}

std::vector<Favourite> loadFavourites()
{
    std::vector<Favourite> out;
    const auto xml = juce::XmlDocument::parse (favouritesFile());
    if (xml == nullptr)
        return out;
    for (auto* fx : xml->getChildWithTagNameIterator ("Favourite"))
    {
        Favourite f;
        f.name = fx->getStringAttribute ("name");
        f.style = (Style) juce::jlimit (0, (int) Style::count - 1, fx->getIntAttribute ("style"));
        for (auto* px : fx->getChildWithTagNameIterator ("Part"))
            f.parts.push_back ({ (Role) juce::jlimit (0, (int) Role::count - 1, px->getIntAttribute ("role")),
                                 px->getStringAttribute ("steps") });
        out.push_back (std::move (f));
    }
    return out;
}

void saveFavourites (const std::vector<Favourite>& favs)
{
    juce::XmlElement root ("PatternFavourites");
    for (const auto& f : favs)
    {
        auto* fx = root.createNewChildElement ("Favourite");
        fx->setAttribute ("name", f.name);
        fx->setAttribute ("style", (int) f.style);
        for (const auto& [r, p] : f.parts)
        {
            auto* px = fx->createNewChildElement ("Part");
            px->setAttribute ("role", (int) r);
            px->setAttribute ("steps", p);
        }
    }
    const auto file = favouritesFile();
    file.getParentDirectory().createDirectory();
    root.writeTo (file);
}
} // namespace Patterns
