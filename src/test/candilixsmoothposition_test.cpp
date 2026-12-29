#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <random>

#include "candilix/smoothposition.h"

namespace {

constexpr double kSpeed = 0.0441 * 2; // samples in a microsecond
constexpr qint64 kPicture = 16667;

/// The biggest difference between two steps of the waveform, in ms
template<typename Position>
double judder(Position position) {
    double least = 1e9;
    double most = -1e9;
    double last = position(100);
    for (int i = 101; i < 1000; ++i) {
        const double now = position(i);
        least = std::min(least, now - last);
        most = std::max(most, now - last);
        last = now;
    }
    return (most - least) / kSpeed / 1000;
}

TEST(CandilixSmoothPositionTest, EvensOutARoughDriver) {
    std::mt19937 random(1);
    // DirectSound: up to a whole buffer of 23 ms wrong
    std::uniform_real_distribution<double> wrong(-11500, 11500);
    std::vector<double> driver;
    for (int i = 0; i < 1000; ++i) {
        driver.push_back((i * kPicture + wrong(random)) * kSpeed);
    }
    candilix::SmoothPosition smooth;
    std::vector<double> shown;
    for (int i = 0; i < 1000; ++i) {
        shown.push_back(smooth.next(driver[i], kSpeed, i * kPicture));
    }
    const double before = judder([&](int i) { return driver[i]; });
    const double after = judder([&](int i) { return shown[i]; });
    EXPECT_GT(before, 30);
    EXPECT_LT(after, 2);
    // and it stays where the song really is
    for (int i = 100; i < 1000; ++i) {
        EXPECT_NEAR(shown[i] / kSpeed / 1000, i * kPicture / 1000.0, 5);
    }
}

TEST(CandilixSmoothPositionTest, FollowsJumpsStopsAndScratchesAtOnce) {
    candilix::SmoothPosition smooth;
    for (int i = 0; i < 50; ++i) {
        smooth.next(i * kPicture * kSpeed, kSpeed, i * kPicture);
    }
    // a jump to a cue point
    EXPECT_DOUBLE_EQ(smooth.next(5000000, kSpeed, 50 * kPicture), 5000000);
    // stopped, then pulled backwards
    EXPECT_DOUBLE_EQ(smooth.next(5000100, 0, 51 * kPicture), 5000100);
    EXPECT_DOUBLE_EQ(smooth.next(5000000, -kSpeed, 52 * kPicture), 5000000);
    EXPECT_DOUBLE_EQ(smooth.next(4999000, -2 * kSpeed, 53 * kPicture), 4999000);
    // asked twice for the same picture, by the waveform and the turntable
    const double first = smooth.next(4998000, -2 * kSpeed, 54 * kPicture);
    EXPECT_NEAR(smooth.next(4998300, -2 * kSpeed, 54 * kPicture), first, 1e-6);
}

} // namespace
