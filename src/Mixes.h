// The sounds in the list: every built-in instrument, then ready-made mixes of them. AGPL-3.0-or-later.
#pragma once
#include "Ses.h"
#include "Trim.h"
#include <algorithm>
namespace eng
{
struct Sound { std::string name, group, file; std::vector<std::pair<int, float>> v; std::string pack; };     // file is relative to the instruments folder, or a full path
inline std::vector<Sound> added();
inline std::vector<Sound> classic()
{
    const std::string K = "Keys/", S = "Strings/", W = "Brass and wind/", M = "Mallets/", B = "Bass and guitar/", X = "Candilix mixes";
    return {
        { "Concert Grand", "Keys", K + "Concert Grand.sfz", { { Reverb, 12 } } }, { "House Upright", "Keys", K + "House Upright.sfz", { { Reverb, 12 } } }, { "Stage Tines", "Keys", K + "Stage Tines.sfz", { { Chorus, 15 }, { Reverb, 10 } } }, { "Reed Electric", "Keys", K + "Reed Electric.sfz", { { Trem, 25 }, { Drive, 10 }, { Reverb, 8 } } }, { "Pipe Organ", "Keys", K + "Pipe Organ.sfz", { { Reverb, 20 } } },
        { "Full Strings", "Strings", S + "Full Strings.sfz", { { Reverb, 20 } } }, { "Short Strings", "Strings", S + "Short Strings.sfz", { { Reverb, 20 } } }, { "Plucked Strings", "Strings", S + "Plucked Strings.sfz", { { Reverb, 20 } } }, { "Solo Violin", "Strings", S + "Solo Violin.sfz", { { Reverb, 22 } } }, { "Concert Harp", "Strings", S + "Concert Harp.sfz", { { Reverb, 20 } } },
        { "Brass Section", "Brass and wind", W + "Brass Section.sfz", { { Reverb, 15 } } }, { "Brass Stabs", "Brass and wind", W + "Brass Stabs.sfz", { { Reverb, 15 } } }, { "Real Flute", "Brass and wind", W + "Real Flute.sfz", { { Reverb, 18 } } }, { "Tenor Sax", "Brass and wind", W + "Tenor Sax.sfz", { { Reverb, 15 } } },
        { "Marimba", "Mallets", M + "Marimba.sfz", { { Reverb, 15 } } }, { "Vibes", "Mallets", M + "Vibes.sfz", { { Reverb, 15 } } }, { "Glockenspiel", "Mallets", M + "Glockenspiel.sfz", { { Reverb, 18 } } },
        { "Finger Bass", "Bass and guitar", B + "Finger Bass.sfz", { { LowG, 2 } } }, { "Clean Guitar", "Bass and guitar", B + "Clean Guitar.sfz", { { Chorus, 10 }, { Reverb, 12 } } },
        { "Live Room Kit", "Drums", "Drums/Live Room Kit.sfz", { { LowG, 2.5f }, { HighG, 3 }, { Reverb, 6 } } }, { "Big Stage Kit", "Drums", "Drums/Big Stage Kit.sfz", { { HighG, 3.5f }, { Reverb, 10 } } }, { "Tight Funk Kit", "Drums", "Drums/Tight Funk Kit.sfz", { { HighG, 3 }, { Reverb, 3 } } }, { "Brush Kit", "Drums", "Drums/Brush Kit.sfz", { { HighG, 2 }, { Reverb, 10 } } },
        { "Latin Percussion", "Drums", "Drums/Latin Percussion.sfz", { { Reverb, 8 } } },
        { "Main Room Piano", X, K + "Concert Grand.sfz", { { LowG, -6 }, { MidG, 2 }, { HighG, 6 }, { Drive, 14 }, { Velo, 60 }, { Reverb, 14 } } }, { "Lost in Dub Piano", X, K + "House Upright.sfz", { { LowG, -4 }, { Cutoff, 4500 }, { Drive, 18 }, { Echo, 38 }, { Reverb, 24 } } }, { "Sunday Drive Keys", X, K + "Stage Tines.sfz", { { HighG, 3 }, { Trem, 35 }, { TremRate, 3.2f }, { Chorus, 35 }, { Reverb, 16 } } }, { "All-Nighter Keys", X, K + "Reed Electric.sfz", { { MidG, 3 }, { Drive, 38 }, { Trem, 40 }, { TremRate, 5.6f }, { Reverb, 10 } } },
        { "Mirrorball Strings", X, S + "Full Strings.sfz", { { LowG, -8 }, { HighG, 5 }, { Octave, 3 }, { Chorus, 14 }, { Reverb, 28 }, { Width, 120 } } }, { "Slow Dawn Strings", X, S + "Full Strings.sfz", { { Attack, 45 }, { Release, 45 }, { Cutoff, 7000 }, { Chorus, 22 }, { Reverb, 48 }, { Width, 130 } } },
        { "Skank Horns", X, W + "Brass Stabs.sfz", { { LowG, -5 }, { MidG, 3 }, { HighG, 3 }, { Drive, 16 }, { Reverb, 10 } } }, { "Two-Step Vibes", X, M + "Vibes.sfz", { { HighG, 3 }, { Echo, 26 }, { Reverb, 22 }, { Chorus, 12 } } }, { "Deep Marimba", X, M + "Marimba.sfz", { { Octave, 1 }, { LowG, 3 }, { Echo, 18 }, { Reverb, 18 } } },
        { "Dub Plate Bass", X, B + "Finger Bass.sfz", { { LowG, 6 }, { HighG, -6 }, { Cutoff, 1100 }, { Drive, 16 }, { Width, 30 } } }, { "Disco Chop Guitar", X, B + "Clean Guitar.sfz", { { LowG, -8 }, { MidG, 2 }, { HighG, 6 }, { Chorus, 22 }, { Reverb, 10 } } },
        { "Dub Room Drums", X, "Drums/Big Stage Kit.sfz", { { LowG, 3 }, { HighG, -3 }, { Cutoff, 9000 }, { Drive, 8 }, { Reverb, 34 } } }, { "Dusty Breaks", X, "Drums/Tight Funk Kit.sfz", { { LowG, 2 }, { MidG, 2 }, { Cutoff, 8000 }, { Drive, 26 }, { Reverb, 6 }, { Width, 70 } } },
    };
}
// Every built-in sound, with the new ones placed at the end of the family they belong to and the ready-made mixes last
inline std::vector<Sound> builtIn()
{
    std::vector<Sound> all = classic(), more = added(), out; std::vector<std::string> order; auto note = [&] (const std::string& g) { if (std::find (order.begin(), order.end(), g) == order.end()) order.push_back (g); };
    for (auto& q : all) if (q.group != "Candilix mixes") note (q.group); for (auto& q : more) note (q.group); note ("Candilix mixes"); for (auto& g : order) for (auto* list : { &all, &more }) for (auto& q : *list) if (q.group == g) out.push_back (q); return out;
}
inline float trimFor (const std::string& name) { for (auto& t : kTrim) if (name == t.first) return t.second; return 0; }
}
#include "More.h"
