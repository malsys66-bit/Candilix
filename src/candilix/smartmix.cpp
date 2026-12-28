#include "candilix/smartmix.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace candilix {

namespace {
constexpr int kBeatsInBar = 4;
constexpr double kLargestSpeedChange = 0.08;
constexpr double kLongestMix = 34; // seconds
constexpr double kMinSongSeconds = 40;

using Sums = std::vector<std::array<double, 4>>;

/// Average loudness of the beats from `from` up to `to`
std::array<double, 4> average(const Sums& sums, int from, int to) {
    const int last = static_cast<int>(sums.size()) - 1;
    from = std::clamp(from, 0, last);
    to = std::clamp(to, 0, last);
    std::array<double, 4> result{};
    if (to > from) {
        for (int i = 0; i < 4; ++i) {
            result[i] = (sums[to][i] - sums[from][i]) / (to - from);
        }
    }
    return result;
}

/// How much the sound changes at a beat
double change(const Sums& sums, int beat, int width) {
    const auto before = average(sums, beat - width, beat);
    const auto after = average(sums, beat, beat + width);
    double sum = 0;
    for (int i = 0; i < 4; ++i) {
        sum += std::abs(after[i] - before[i]);
    }
    return sum;
}
} // namespace

SongParts findParts(const SongSound& sound) {
    SongParts parts;
    const int count = static_cast<int>(std::min(sound.beats.size(), sound.loudness.size()));
    if (count < 64 || sound.lastSound - sound.firstSound < kMinSongSeconds) {
        return parts;
    }
    const auto& beats = sound.beats;
    parts.bar = (beats[count - 1] - beats[0]) / (count - 1) * kBeatsInBar;
    Sums sums(count + 1);
    std::vector<float> sorted;
    for (int i = 0; i < count; ++i) {
        const auto& beat = sound.loudness[i];
        const double values[] = {beat.low, beat.mid, beat.high, beat.all};
        for (int k = 0; k < 4; ++k) {
            sums[i + 1][k] = sums[i][k] + values[k];
        }
        if (beats[i] >= sound.firstSound && beats[i] <= sound.lastSound) {
            sorted.push_back(beat.all);
        }
    }
    if (sorted.size() < 48) {
        return parts;
    }
    std::sort(sorted.begin(), sorted.end());
    const double body = sorted[sorted.size() * 6 / 10];

    // Songs change at the start of a bar. That tells which beat is the first.
    int one = 0;
    double best = -1;
    for (int offset = 0; offset < kBeatsInBar; ++offset) {
        double score = 0;
        for (int i = offset; i < count; i += kBeatsInBar) {
            const double step = change(sums, i, 8);
            score += step * step;
        }
        if (score > best * 1.001) {
            best = score;
            one = offset;
        }
    }

    const auto firstBarAfter = [&](double time) {
        int i = one;
        while (i + kBeatsInBar < count && beats[i] < time) {
            i += kBeatsInBar;
        }
        return i;
    };
    const int start = firstBarAfter(sound.firstSound - parts.bar * 0.3);
    parts.start = beats[start];
    parts.end = sound.lastSound;

    // "Going" is two bars in a row about as loud as most of the song
    const auto isGoing = [&](int from, int to) {
        return average(sums, from, to)[3] >= 0.8 * body;
    };
    int bodyStart = start;
    for (int i = start; i + 8 <= count && beats[i] < sound.firstSound + 0.4 * (parts.end - parts.start);
            i += kBeatsInBar) {
        if (isGoing(i, i + 4) && isGoing(i, i + 8)) {
            bodyStart = i;
            break;
        }
    }
    parts.bodyStart = beats[bodyStart];

    int lastBar = one;
    while (lastBar + kBeatsInBar < count && beats[lastBar + kBeatsInBar] <= parts.end + 0.05) {
        lastBar += kBeatsInBar;
    }
    int bodyEnd = lastBar;
    for (int i = lastBar; i - 8 >= 0 && beats[i] > parts.start + 0.5 * (parts.end - parts.start);
            i -= kBeatsInBar) {
        if (isGoing(i - 4, i) && isGoing(i - 8, i)) {
            bodyEnd = i;
            break;
        }
    }
    parts.bodyEnd = beats[bodyEnd];

    // No outro: the largest change between 4 and 16 bars before the end
    int late = std::max(start, lastBar - 4 * kBeatsInBar);
    best = -1;
    for (int bars = 4; bars <= 16; ++bars) {
        const int i = lastBar - bars * kBeatsInBar;
        if (i < 16 || beats[i] < parts.start + 0.6 * (parts.end - parts.start)) {
            break;
        }
        // Whole phrases of 4 or 8 bars are more likely
        const double score = change(sums, i, 16) *
                (bars % 8 == 0 ? 1.3 : bars % 4 == 0 ? 1.15 : 1.0);
        if (score > best) {
            best = score;
            late = i;
        }
    }
    parts.lateChange = beats[late];
    parts.valid = parts.end > parts.start && parts.bar > 0.5 && parts.bar < 8;
    return parts;
}

double silentStart(const MixSide& next) {
    return next.fromZero ? std::min(next.parts.start, 8.0) : 0;
}

MixPlan planMix(const MixSide& playing, const MixSide& next) {
    MixPlan plan;
    const SongParts& a = playing.parts;
    const SongParts& b = next.parts;
    if (!a.valid || !b.valid) {
        return plan;
    }
    if (playing.bpm > 0 && next.bpm > 0) {
        double speed = playing.bpm / next.bpm;
        for (const double factor : {0.5, 2.0}) {
            if (std::abs(speed * factor - 1) < std::abs(speed - 1)) {
                speed *= factor;
            }
        }
        plan.speed = std::abs(speed - 1) <= kLargestSpeedChange ? speed : 0;
    } else {
        plan.speed = 0;
    }

    const double outro = a.end - a.bodyEnd;
    const double intro = b.bodyStart - b.start;
    const int outroBars = static_cast<int>(outro / a.bar + 0.3);
    const int introBars = static_cast<int>(intro / b.bar + 0.3);
    if (playing.whole) {
        // Nobody may be cut off in the middle of singing
        plan.bars = std::max(1, static_cast<int>(std::ceil(4 / a.bar)));
        plan.out = std::max(a.start, std::max(a.bodyEnd, a.end - plan.bars * a.bar));
    } else if (outroBars >= 4) {
        plan.out = a.bodyEnd;
        plan.bars = outroBars;
    } else {
        // Two songs at full volume: keep it short, unless the next one has room
        plan.out = a.lateChange;
        plan.bars = std::max(2,
                std::min(static_cast<int>((a.end - a.lateChange) / a.bar + 0.1),
                        introBars >= 8 ? 8 : 4));
    }
    if (!playing.whole) {
        // Without an intro the next song has to come in quickly, too
        plan.bars = std::min(plan.bars, introBars >= 4 ? introBars : 4);
        if (plan.speed == 0) {
            // Beats that don't match must not be heard together for long
            plan.bars = std::min(plan.bars, 2);
        }
        for (const int bars : {16, 8, 4, 2}) {
            if (plan.bars >= bars && (bars * a.bar <= kLongestMix || bars == 2)) {
                plan.bars = bars;
                break;
            }
        }
    }
    plan.outEnd = std::min(a.end, plan.out + plan.bars * a.bar);
    if (next.fromZero) {
        plan.in = 0;
        // Silence before the song should pass while the other one still plays
        plan.out = std::max(a.start, plan.out - silentStart(next));
    } else {
        // The next song gets going just when the other one is gone
        plan.in = std::max(b.start, b.bodyStart - plan.bars * b.bar);
        if (introBars < plan.bars) {
            plan.in = b.start;
        }
    }
    plan.valid = plan.outEnd > plan.out + 0.5;
    return plan;
}

} // namespace candilix
