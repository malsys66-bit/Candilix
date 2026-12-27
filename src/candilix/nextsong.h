#pragma once

#include "proto/keys.pb.h"

namespace candilix {

enum class KeyMatch {
    Unknown,
    Same,         // 8A to 8A
    Relative,     // 8A to 8B: same notes, minor to major or back
    Neighbour,    // 8A to 7A or 9A: one step on the wheel
    EnergyBoost,  // 8A to 10A: two steps up
    Clash,
};

/// How well a song follows the one that is playing.
struct NextSongMatch {
    double score = 0;        // 0 to 1
    double tempoChange = 0;  // speed change the next song needs, in percent
    double tempoFactor = 1;  // 2 if it is mixed in at half time, 0.5 at double time
    KeyMatch key = KeyMatch::Unknown;
};

/// Pass 0 or INVALID for a tempo or key that isn't known.
NextSongMatch matchNextSong(double playingBpm,
        mixxx::track::io::key::ChromaticKey playingKey,
        double nextBpm,
        mixxx::track::io::key::ChromaticKey nextKey);

} // namespace candilix
