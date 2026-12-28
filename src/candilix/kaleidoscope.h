#pragma once

#include <QImage>
#include <array>
#include <cstdint>
#include <vector>

namespace candilix {

/// Loudness of the bass, middle and treble, 0 to 1
struct MusicLevels {
    float low = 0;
    float mid = 0;
    float high = 0;
    bool operator==(const MusicLevels&) const = default;
};

/// Draws a round kaleidoscope that moves with the music: coloured glass seen
/// between mirrors, like in the toy. Every song gets its own glass.
class Kaleidoscope {
  public:
    explicit Kaleidoscope(uint32_t seed);

    /// A square picture, transparent around the round part. `seconds` is the
    /// time since the last picture.
    QImage draw(int size, double seconds, const MusicLevels& levels);

  private:
    static constexpr int kGlass = 512; // a power of 2
    struct Point {
        float x;
        float y;
        float radius;
        float edge; // 0 outside, 1 inside
    };

    void makeGlass(uint32_t seed);
    void makeMirrors(int size, int mirrors);

    std::vector<std::array<float, 3>> m_glass;
    std::vector<Point> m_points;
    int m_size = 0;
    int m_mirrors = 0;
    int m_turn;
    double m_time = 0;
    double m_travel = 0;
    double m_angle = 0;
    double m_spin = 1;
    double m_sinceChange = 0;
    MusicLevels m_smooth;
};

} // namespace candilix
