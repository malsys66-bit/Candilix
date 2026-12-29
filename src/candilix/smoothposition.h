#pragma once

#include <QtGlobal>
#include <cmath>

namespace candilix {

/// Makes the position of a playing song move evenly on the screen.
///
/// The position comes from the sound driver, and some drivers, such as Windows
/// DirectSound, tell the time only roughly: the position is a few milliseconds
/// early in one picture and late in the next, which looks like judder. Here the
/// song moves on with its own speed, and only the average of many pictures
/// corrects it. A jump of the song is followed at once.
class SmoothPosition {
  public:
    /// position: where the driver says the song is when the picture is seen
    /// speed: how far the song moves in one microsecond
    /// now: the time at which the picture is seen, in microseconds
    /// maxError: a bigger difference, in microseconds, is a jump
    double next(double position, double speed, qint64 now, double maxError = kMaxError) {
        const double elapsed = static_cast<double>(now - m_time);
        const bool same = m_speed != 0 && std::abs(speed - m_speed) <= std::abs(m_speed) * 0.02;
        if (speed == 0 || !same || elapsed < -100000 || elapsed > 1000000) {
            return start(position, speed, now);
        }
        const double predicted = m_position + speed * elapsed;
        const double error = (position - predicted) / speed;
        if (std::abs(error) > maxError) {
            return start(position, speed, now);
        }
        const double part = elapsed > 0 ? 1 - std::exp(-elapsed / kSettleTime) : 0;
        m_position = predicted + (position - predicted) * part;
        m_speed = speed;
        m_time = now;
        return m_position;
    }

  private:
    static constexpr double kMaxError = 80000;    // 80 ms
    static constexpr double kSettleTime = 400000; // 0.4 s

    double start(double position, double speed, qint64 now) {
        m_position = position;
        m_speed = speed;
        m_time = now;
        return position;
    }

    double m_position = 0;
    double m_speed = 0;
    qint64 m_time = 0;
};

} // namespace candilix
