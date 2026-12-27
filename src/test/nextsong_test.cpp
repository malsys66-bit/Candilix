#include "candilix/nextsong.h"

#include <gtest/gtest.h>

using candilix::KeyMatch;
using candilix::matchNextSong;
using namespace mixxx::track::io::key;

TEST(NextSongTest, KeysFollowTheWheel) {
    // A minor is 8A
    EXPECT_EQ(KeyMatch::Same, matchNextSong(124, A_MINOR, 124, A_MINOR).key);
    EXPECT_EQ(KeyMatch::Relative, matchNextSong(124, A_MINOR, 124, C_MAJOR).key);     // 8B
    EXPECT_EQ(KeyMatch::Neighbour, matchNextSong(124, A_MINOR, 124, E_MINOR).key);    // 9A
    EXPECT_EQ(KeyMatch::Neighbour, matchNextSong(124, A_MINOR, 124, D_MINOR).key);    // 7A
    EXPECT_EQ(KeyMatch::EnergyBoost, matchNextSong(124, A_MINOR, 124, B_MINOR).key);  // 10A
    EXPECT_EQ(KeyMatch::Clash, matchNextSong(124, A_MINOR, 124, G_MINOR).key);        // 6A
    EXPECT_EQ(KeyMatch::Clash, matchNextSong(124, A_MINOR, 124, E_FLAT_MINOR).key);   // 2A
    // The wheel closes: 12B (E major) and 1B (B major)
    EXPECT_EQ(KeyMatch::Neighbour, matchNextSong(124, E_MAJOR, 124, B_MAJOR).key);
    EXPECT_EQ(KeyMatch::Unknown, matchNextSong(124, INVALID, 124, A_MINOR).key);
}

TEST(NextSongTest, TempoChange) {
    EXPECT_NEAR(-4.62, matchNextSong(124, A_MINOR, 130, A_MINOR).tempoChange, 0.01);
    const auto half = matchNextSong(174, A_MINOR, 87, A_MINOR);
    EXPECT_DOUBLE_EQ(0, half.tempoChange);
    EXPECT_DOUBLE_EQ(2, half.tempoFactor);
    const auto doubled = matchNextSong(70, A_MINOR, 140, A_MINOR);
    EXPECT_DOUBLE_EQ(0, doubled.tempoChange);
    EXPECT_DOUBLE_EQ(0.5, doubled.tempoFactor);
}

TEST(NextSongTest, Ranking) {
    const auto score = [](double bpm, ChromaticKey key) {
        return matchNextSong(124, A_MINOR, bpm, key).score;
    };
    EXPECT_DOUBLE_EQ(1, score(124, A_MINOR));
    EXPECT_GT(score(124, A_MINOR), score(125, E_MINOR));
    EXPECT_GT(score(125, E_MINOR), score(125, B_MINOR));
    EXPECT_GT(score(125, B_MINOR), score(125, E_FLAT_MINOR));
    // a small tempo step in key beats the same tempo in a clashing key
    EXPECT_GT(score(128, A_MINOR), score(124, E_FLAT_MINOR));
    // too fast to be mixed, even in the same key
    EXPECT_DOUBLE_EQ(0, score(150, A_MINOR));
    EXPECT_DOUBLE_EQ(0, score(0, A_MINOR));
    EXPECT_DOUBLE_EQ(0, matchNextSong(0, A_MINOR, 124, A_MINOR).score);
}
