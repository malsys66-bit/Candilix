#pragma once

#include <vector>

namespace candilix {

/// What is known about a song when a mix is planned. All times are seconds in
/// the file.
struct SongSound {
    std::vector<double> beats;
    /// Loudness of bass, middle, treble and everything, 0 to 1, from beat to beat
    struct Beat {
        float low = 0;
        float mid = 0;
        float high = 0;
        float all = 0;
    };
    std::vector<Beat> loudness; // as many as beats
    double firstSound = 0;
    double lastSound = 0;
};

/// The parts of a song that matter for mixing. They start on the first beat of
/// a bar.
struct SongParts {
    bool valid = false;
    double bar = 0;       // seconds that a bar lasts
    double start = 0;     // first bar with sound
    double bodyStart = 0; // here the intro ends and the song gets going
    double bodyEnd = 0;   // here the outro begins
    double end = 0;       // last sound
    double lateChange = 0; // a good place to leave a song that has no outro
};

SongParts findParts(const SongSound& sound);

struct MixPlan {
    bool valid = false;
    double out = 0;    // the playing song starts to leave here
    double outEnd = 0; // and is gone here
    double in = 0;     // the next song starts here
    int bars = 0;
    double speed = 1;  // for the next song, so that the beats match; 0: they can't
};

struct MixSide {
    SongParts parts;
    double bpm = 0;      // as it is heard
    bool whole = false;  // karaoke: play it to the end
    bool fromZero = false; // start at 0:00
};

/// Seconds of silence that are heard before a song that starts at 0:00
double silentStart(const MixSide& next);

/// The best place to leave the playing song and to come into the next one.
MixPlan planMix(const MixSide& playing, const MixSide& next);

} // namespace candilix
