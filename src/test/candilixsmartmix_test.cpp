#include <gtest/gtest.h>

#include "candilix/smartmix.h"

namespace {
using namespace candilix;

/// Each entry: number of bars and how loud they are. 120 BPM, a bar lasts 2 s.
SongSound song(const std::vector<std::pair<int, float>>& bars, int pickup = 0) {
    SongSound sound;
    double time = 0.1;
    const auto add = [&](float level, bool one) {
        sound.beats.push_back(time);
        sound.loudness.push_back({level, level * (one ? 1.05f : 1), level * 0.6f, level});
        time += 0.5;
    };
    for (int i = 0; i < pickup; ++i) {
        add(0.02f, false);
    }
    for (const auto& [count, level] : bars) {
        for (int i = 0; i < count * 4; ++i) {
            add(level, i % 4 == 0);
        }
    }
    sound.firstSound = 0.1 + pickup * 0.5;
    sound.lastSound = time;
    return sound;
}

double barAt(int bar, int pickup = 0) {
    return 0.1 + pickup * 0.5 + bar * 2;
}

TEST(CandilixSmartMixTest, FindsIntroAndOutro) {
    const SongParts parts = findParts(song({{16, 0.3f}, {64, 0.8f}, {16, 0.35f}}, 3));
    ASSERT_TRUE(parts.valid);
    EXPECT_NEAR(parts.bar, 2, 0.001);
    EXPECT_NEAR(parts.start, barAt(0, 3), 0.01);
    EXPECT_NEAR(parts.bodyStart, barAt(16, 3), 0.01);
    EXPECT_NEAR(parts.bodyEnd, barAt(80, 3), 0.01);
}

TEST(CandilixSmartMixTest, NextSongGetsGoingWhenTheOtherIsGone) {
    MixSide playing{findParts(song({{16, 0.3f}, {64, 0.8f}, {16, 0.35f}})), 120};
    MixSide next{findParts(song({{24, 0.3f}, {64, 0.8f}, {8, 0.3f}})), 124};
    const MixPlan plan = planMix(playing, next);
    ASSERT_TRUE(plan.valid);
    EXPECT_EQ(plan.bars, 16);
    EXPECT_NEAR(plan.out, barAt(80), 0.01);
    EXPECT_NEAR(plan.outEnd, barAt(96), 0.01);
    EXPECT_NEAR(plan.in, barAt(24 - 16), 0.01);
    EXPECT_NEAR(plan.speed, 120.0 / 124, 0.001);
}

TEST(CandilixSmartMixTest, SongsWithoutIntroAndOutroMixShort) {
    MixSide playing{findParts(song({{60, 0.8f}, {8, 0.65f}})), 120};
    MixSide next{findParts(song({{64, 0.8f}})), 120};
    const MixPlan plan = planMix(playing, next);
    ASSERT_TRUE(plan.valid);
    EXPECT_EQ(plan.bars, 4);
    EXPECT_NEAR(plan.out, barAt(60), 0.01);
    EXPECT_NEAR(plan.in, barAt(0), 0.01);
}

TEST(CandilixSmartMixTest, BeatsThatDoNotMatch) {
    MixSide playing{findParts(song({{64, 0.8f}, {16, 0.3f}})), 120};
    MixSide next{findParts(song({{16, 0.3f}, {64, 0.8f}})), 97};
    const MixPlan plan = planMix(playing, next);
    ASSERT_TRUE(plan.valid);
    EXPECT_EQ(plan.speed, 0);
    EXPECT_EQ(plan.bars, 2);
    next.bpm = 61; // half time
    EXPECT_NEAR(planMix(playing, next).speed, 60.0 / 61, 0.001);
}

TEST(CandilixSmartMixTest, KaraokeIsNotCutOff) {
    MixSide playing{findParts(song({{64, 0.8f}, {8, 0.5f}})), 120, true, true};
    MixSide next{findParts(song({{16, 0.3f}, {64, 0.8f}})), 120, true, true};
    const MixPlan plan = planMix(playing, next);
    ASSERT_TRUE(plan.valid);
    EXPECT_GT(plan.out, playing.parts.end - 6);
    EXPECT_EQ(plan.in, 0);
}

TEST(CandilixSmartMixTest, TooShort) {
    EXPECT_FALSE(findParts(song({{8, 0.5f}})).valid);
    EXPECT_FALSE(findParts({}).valid);
}
} // namespace
