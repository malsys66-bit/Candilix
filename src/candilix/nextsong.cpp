#include "candilix/nextsong.h"

#include <cmath>
#include <cstdlib>

#include "track/keyutils.h"

namespace candilix {

namespace {

using mixxx::track::io::key::ChromaticKey;

// Changing the speed by up to 8 % is the usual range of a pitch fader. A song
// that needs more is never a good match, whatever its key is.
constexpr double kEasyChange = 1.0;
constexpr double kLargestChange = 8.0;
// Songs without a measured key rank below any that go well together
constexpr double kUnknownKeyScore = 0.3;

KeyMatch matchKeys(ChromaticKey playing, ChromaticKey next) {
    if (playing == mixxx::track::io::key::INVALID || next == mixxx::track::io::key::INVALID) {
        return KeyMatch::Unknown;
    }
    // Position on the wheel that DJs use: neighbours share all but one note
    const int steps = (KeyUtils::keyToOpenKeyNumber(next) -
                              KeyUtils::keyToOpenKeyNumber(playing) + 12) %
            12;
    const bool sameMode = KeyUtils::keyIsMajor(playing) == KeyUtils::keyIsMajor(next);
    if (steps == 0) {
        return sameMode ? KeyMatch::Same : KeyMatch::Relative;
    }
    if (sameMode && (steps == 1 || steps == 11)) {
        return KeyMatch::Neighbour;
    }
    if (sameMode && steps == 2) {
        return KeyMatch::EnergyBoost;
    }
    return KeyMatch::Clash;
}

double keyScore(KeyMatch match) {
    switch (match) {
    case KeyMatch::Same:
        return 1.0;
    case KeyMatch::Relative:
    case KeyMatch::Neighbour:
        return 0.9;
    case KeyMatch::EnergyBoost:
        return 0.65;
    case KeyMatch::Unknown:
        return kUnknownKeyScore;
    case KeyMatch::Clash:
        break;
    }
    return 0.0;
}

} // namespace

NextSongMatch matchNextSong(double playingBpm,
        ChromaticKey playingKey,
        double nextBpm,
        ChromaticKey nextKey) {
    NextSongMatch match;
    match.key = matchKeys(playingKey, nextKey);
    if (!(playingBpm > 0) || !(nextBpm > 0)) {
        return match;
    }
    match.tempoChange = (playingBpm / nextBpm - 1) * 100;
    // A 87 BPM song also fits a 174 BPM one, beat for every second beat
    for (const double factor : {0.5, 2.0}) {
        const double change = (playingBpm / (nextBpm * factor) - 1) * 100;
        if (std::abs(change) < std::abs(match.tempoChange)) {
            match.tempoChange = change;
            match.tempoFactor = factor;
        }
    }
    const double change = std::abs(match.tempoChange);
    double tempoScore = 1.0;
    if (change > kLargestChange) {
        tempoScore = 0.0;
    } else if (change > kEasyChange) {
        tempoScore = 1.0 - 0.7 * (change - kEasyChange) / (kLargestChange - kEasyChange);
    }
    if (match.tempoFactor != 1) {
        tempoScore *= 0.85;
    }
    // Multiplying in part keeps a perfect key from hiding an impossible tempo
    match.score = tempoScore * (0.45 + 0.55 * keyScore(match.key));
    return match;
}

} // namespace candilix
