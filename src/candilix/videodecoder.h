#pragma once

#include <QImage>
#include <QString>
#include <memory>

namespace candilix {

/// Reads the pictures of a video file one after the other. Used from one
/// thread only. Windows uses its own Media Foundation, Linux uses FFmpeg.
class VideoDecoder {
  public:
    virtual ~VideoDecoder() = default;
    /// Returns nullptr if the file has no pictures that can be read.
    static std::unique_ptr<VideoDecoder> open(const QString& path);
    /// The next picture and its time in seconds; false at the end.
    virtual bool read(QImage* pImage, double* pTime) = 0;
    /// Continue at or shortly before the given time.
    virtual bool seek(double seconds) = 0;

  protected:
    /// Larger pictures are made smaller to keep the decks running smoothly.
    static QSize limitSize(QSize size) {
        constexpr QSize kLimit(1920, 1080);
        return size.width() > kLimit.width() || size.height() > kLimit.height()
                ? size.scaled(kLimit, Qt::KeepAspectRatio)
                : size;
    }
};

} // namespace candilix
