#include "candilix/cdgdecoder.h"

#include <QFile>
#include <cstring>
#include <utility>

namespace candilix {

namespace {
constexpr int kPacketSize = 24;
constexpr int kPacketsPerSecond = 300;
constexpr qint64 kMaxFileSize = 100 * 1024 * 1024;
} // namespace

bool CdgDecoder::load(const QString& path) {
    m_data.clear();
    reset();
    QFile file(path);
    if (file.size() > kMaxFileSize || !file.open(QIODevice::ReadOnly)) {
        return false;
    }
    m_data = file.readAll();
    return m_data.size() >= kPacketSize;
}

double CdgDecoder::duration() const {
    return static_cast<double>(m_data.size() / kPacketSize) / kPacketsPerSecond;
}

void CdgDecoder::reset() {
    m_position = 0;
    m_pixels.fill(0);
    m_colours.fill(qRgb(0, 0, 0));
    m_offsetX = m_offsetY = 0;
    m_dirty = true;
}

bool CdgDecoder::seek(double seconds) {
    const int count = static_cast<int>(m_data.size() / kPacketSize);
    const int target = static_cast<int>(
            qBound(0.0, seconds * kPacketsPerSecond, static_cast<double>(count)));
    if (target < m_position) {
        // Each packet changes the picture before it, so going back starts over.
        reset();
    }
    const auto* pData = reinterpret_cast<const uchar*>(m_data.constData());
    for (; m_position < target; ++m_position) {
        run(pData + static_cast<qsizetype>(m_position) * kPacketSize);
    }
    return std::exchange(m_dirty, false);
}

void CdgDecoder::run(const uchar* p) {
    if ((p[0] & 0x3F) != 0x09) {
        return;
    }
    const uchar* d = p + 4;
    const int instruction = p[1] & 0x3F;
    switch (instruction) {
    case 1: // clear screen
        m_pixels.fill(d[0] & 0x0F);
        m_offsetX = m_offsetY = 0;
        break;
    case 2: // border
        for (int y = 0; y < kHeight; ++y) {
            for (int x = 0; x < kWidth; ++x) {
                if (x < 6 || x >= kWidth - 6 || y < 12 || y >= kHeight - 12) {
                    m_pixels[y * kWidth + x] = d[0] & 0x0F;
                }
            }
        }
        break;
    case 6:    // tile
    case 38: { // tile, XOR
        const uchar colour[2] = {static_cast<uchar>(d[0] & 0x0F), static_cast<uchar>(d[1] & 0x0F)};
        const int top = (d[2] & 0x1F) * 12;
        const int left = (d[3] & 0x3F) * 6;
        if (top > kHeight - 12 || left > kWidth - 6) {
            return;
        }
        for (int y = 0; y < 12; ++y) {
            for (int x = 0; x < 6; ++x) {
                const uchar c = colour[(d[4 + y] >> (5 - x)) & 1];
                uchar& pixel = m_pixels[(top + y) * kWidth + left + x];
                pixel = instruction == 38 ? pixel ^ c : c;
            }
        }
        break;
    }
    case 20:   // scroll, fill with colour
    case 24: { // scroll, wrap round
        const uchar fill = d[0] & 0x0F;
        const int hCommand = (d[1] & 0x30) >> 4;
        const int vCommand = (d[2] & 0x30) >> 4;
        m_offsetX = qMin(d[1] & 0x07, 5);
        m_offsetY = qMin(d[2] & 0x0F, 11);
        const int dx = hCommand == 1 ? 6 : hCommand == 2 ? -6 : 0;
        const int dy = vCommand == 1 ? 12 : vCommand == 2 ? -12 : 0;
        if (dx != 0 || dy != 0) {
            const auto before = m_pixels;
            for (int y = 0; y < kHeight; ++y) {
                for (int x = 0; x < kWidth; ++x) {
                    int fromX = x - dx;
                    int fromY = y - dy;
                    const bool outside = fromX < 0 || fromX >= kWidth || fromY < 0 || fromY >= kHeight;
                    fromX = (fromX + kWidth) % kWidth;
                    fromY = (fromY + kHeight) % kHeight;
                    m_pixels[y * kWidth + x] = outside && instruction == 20
                            ? fill
                            : before[fromY * kWidth + fromX];
                }
            }
        }
        break;
    }
    case 30: // colours 0-7
    case 31: // colours 8-15
        for (int i = 0; i < 8; ++i) {
            const int high = d[i * 2] & 0x3F;
            const int low = d[i * 2 + 1] & 0x3F;
            const int r = (high >> 2) & 0x0F;
            const int g = ((high & 0x03) << 2) | ((low >> 4) & 0x03);
            const int b = low & 0x0F;
            m_colours[(instruction - 30) * 8 + i] = qRgb(r * 17, g * 17, b * 17);
        }
        break;
    default:
        return;
    }
    m_dirty = true;
}

QImage CdgDecoder::image() const {
    QImage image(kWidth - 12, kHeight - 24, QImage::Format_RGB32);
    for (int y = 0; y < image.height(); ++y) {
        auto* pLine = reinterpret_cast<QRgb*>(image.scanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            pLine[x] = m_colours[m_pixels[(y + 12 + m_offsetY) * kWidth + x + 6 + m_offsetX]];
        }
    }
    return image;
}

} // namespace candilix
