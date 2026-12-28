#pragma once

#include <QByteArray>
#include <QImage>
#include <QString>
#include <array>

namespace candilix {

/// Draws the pictures of a CD+G karaoke file (.cdg) for any point in time.
class CdgDecoder {
  public:
    static constexpr int kVisibleWidth = 288;
    static constexpr int kVisibleHeight = 192;
    bool load(const QString& path);
    /// Returns true if the picture changed since the last call.
    bool seek(double seconds);
    /// The visible area, 288x192.
    QImage image() const;
    double duration() const;

  private:
    void reset();
    void run(const uchar* pPacket);

    QByteArray m_data;
    int m_position = 0; // next packet
    bool m_dirty = true;
    static constexpr int kWidth = 300;
    static constexpr int kHeight = 216;
    std::array<uchar, kWidth * kHeight> m_pixels{};
    std::array<QRgb, 16> m_colours{};
    int m_offsetX = 0;
    int m_offsetY = 0;
};

} // namespace candilix
