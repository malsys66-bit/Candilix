#include "candilix/kaleidoscope.h"

#include <QPainter>
#include <QPolygonF>
#include <QRandomGenerator>
#include <algorithm>
#include <cmath>
#include <numbers>

namespace candilix {

namespace {
constexpr std::array<int, 5> kMirrors = {6, 8, 12, 10, 16};
constexpr double kChangeSeconds = 14;
constexpr float kPi = std::numbers::pi_v<float>;
} // namespace

Kaleidoscope::Kaleidoscope(uint32_t seed)
        : m_turn(static_cast<int>(seed % kMirrors.size())) {
    makeGlass(seed);
}

void Kaleidoscope::makeGlass(uint32_t seed) {
    QRandomGenerator random(seed);
    const auto number = [&random](double from, double to) {
        return from + random.generateDouble() * (to - from);
    };
    QImage image(kGlass, kGlass, QImage::Format_RGB32);
    image.fill(QColor(0x3A, 0x1E, 0x5A));
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    // The orange of Candilix, its opposite, and two more that differ per song
    const double base = number(0, 1);
    const double hues[] = {0.08, 0.57, base, std::fmod(base + 0.33, 1.0), 0.92};
    for (int i = 0; i < 260; ++i) {
        const double hue = hues[random.bounded(5)] + number(-0.03, 0.03);
        QColor colour = QColor::fromHsvF(static_cast<float>(hue - std::floor(hue)),
                static_cast<float>(number(0.65, 1)),
                static_cast<float>(number(0.75, 1)));
        colour.setAlphaF(static_cast<float>(number(0.55, 0.95)));
        const QPointF centre(number(0, kGlass), number(0, kGlass));
        const double size = number(14, i < 40 ? 95 : 48);
        QPolygonF shape;
        const int corners = random.bounded(3, 6);
        const double turn = number(0, 6.28);
        for (int c = 0; c < corners; ++c) {
            const double angle = turn + c * 6.2832 / corners + number(-0.3, 0.3);
            shape << centre + QPointF(std::cos(angle), std::sin(angle)) * size;
        }
        const bool round = random.bounded(5) == 0;
        painter.setPen(QPen(QColor(255, 255, 255, 60), 1.5));
        painter.setBrush(colour);
        // Also across the edges, so that the glass can go on without end
        for (int dx = -1; dx <= 1; ++dx) {
            for (int dy = -1; dy <= 1; ++dy) {
                const QPointF shift(dx * kGlass, dy * kGlass);
                if (round) {
                    painter.drawEllipse(centre + shift, size * 0.55, size * 0.55);
                } else {
                    painter.drawPolygon(shape.translated(shift));
                }
            }
        }
    }
    painter.end();
    m_glass.resize(kGlass * kGlass);
    for (int y = 0; y < kGlass; ++y) {
        const auto* pLine = reinterpret_cast<const QRgb*>(image.constScanLine(y));
        for (int x = 0; x < kGlass; ++x) {
            m_glass[y * kGlass + x] = {static_cast<float>(qRed(pLine[x])),
                    static_cast<float>(qGreen(pLine[x])),
                    static_cast<float>(qBlue(pLine[x]))};
        }
    }
}

void Kaleidoscope::makeMirrors(int size, int mirrors) {
    m_size = size;
    m_mirrors = mirrors;
    m_points.resize(static_cast<std::size_t>(size) * size);
    const float half = static_cast<float>(size) / 2;
    const float wedge = 2 * kPi / static_cast<float>(mirrors);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const float dx = (static_cast<float>(x) + 0.5f - half) / half;
            const float dy = (static_cast<float>(y) + 0.5f - half) / half;
            const float radius = std::sqrt(dx * dx + dy * dy);
            float angle = std::atan2(dy, dx) + kPi;
            angle = std::fmod(angle, wedge);
            if (angle > wedge / 2) {
                angle = wedge - angle;
            }
            m_points[static_cast<std::size_t>(y) * size + x] = {radius * std::cos(angle),
                    radius * std::sin(angle),
                    radius,
                    std::clamp((1 - radius) * half / 2, 0.0f, 1.0f)};
        }
    }
}

QImage Kaleidoscope::draw(int size, double seconds, const MusicLevels& levels) {
    seconds = std::clamp(seconds, 0.0, 0.2);
    const auto follow = [seconds](float* pValue, float target) {
        // Up at once, down slowly. This follows the beat without flicker.
        const double speed = target > *pValue ? 18 : 4;
        *pValue += (target - *pValue) * static_cast<float>(1 - std::exp(-seconds * speed));
    };
    follow(&m_smooth.low, levels.low);
    follow(&m_smooth.mid, levels.mid);
    follow(&m_smooth.high, levels.high);
    m_time += seconds;
    m_sinceChange += seconds;
    if (m_sinceChange > kChangeSeconds) {
        m_sinceChange = 0;
        m_turn = (m_turn + 1) % static_cast<int>(kMirrors.size());
        m_spin = -m_spin;
    }
    m_angle += m_spin * seconds * (0.10 + 0.35 * m_smooth.mid);
    m_travel += seconds * (16 + 60 * m_smooth.low);
    if (size != m_size || kMirrors[m_turn] != m_mirrors) {
        makeMirrors(size, kMirrors[m_turn]);
    }

    // The part of the glass that is seen: it turns, moves, and jumps closer
    // with the bass
    const float zoom = static_cast<float>(
            205 + 45 * std::sin(m_time * 0.21) - 60 * m_smooth.low);
    const auto cosine = static_cast<float>(std::cos(m_angle)) * zoom;
    const auto sine = static_cast<float>(std::sin(m_angle)) * zoom;
    const auto x0 = static_cast<float>(
            std::fmod(m_travel, kGlass) + 60 * std::sin(m_time * 0.13) + 16 * kGlass);
    const auto y0 = static_cast<float>(
            std::fmod(m_travel * 0.6, kGlass) + 60 * std::cos(m_time * 0.17) + 16 * kGlass);
    // Colours drift slowly, and the treble makes them brighter
    const auto light = static_cast<float>(0.95 + 0.25 * m_smooth.high + 0.2 * m_smooth.low);
    const float red = light * static_cast<float>(1.0 + 0.18 * std::sin(m_time * 0.23));
    const float green = light * static_cast<float>(0.95 + 0.18 * std::sin(m_time * 0.19 + 2));
    const float blue = light * static_cast<float>(1.0 + 0.18 * std::sin(m_time * 0.17 + 4));
    // A ring of light runs outwards
    const auto ring = static_cast<float>(std::fmod(m_time * 0.32, 1.35));
    const float ringLight = 0.35f * m_smooth.low;

    QImage image(size, size, QImage::Format_ARGB32_Premultiplied);
    const auto* pPoint = m_points.data();
    const auto* pGlass = m_glass.data();
    for (int row = 0; row < size; ++row) {
        auto* pLine = reinterpret_cast<QRgb*>(image.scanLine(row));
        for (int column = 0; column < size; ++column, ++pPoint) {
            if (pPoint->edge <= 0) {
                pLine[column] = 0;
                continue;
            }
            const float u = pPoint->x * cosine - pPoint->y * sine + x0;
            const float v = pPoint->x * sine + pPoint->y * cosine + y0;
            const int ui = static_cast<int>(u);
            const int vi = static_cast<int>(v);
            const float fu = u - static_cast<float>(ui);
            const float fv = v - static_cast<float>(vi);
            const int left = ui & (kGlass - 1);
            const int right = (ui + 1) & (kGlass - 1);
            const int top = (vi & (kGlass - 1)) * kGlass;
            const int bottom = ((vi + 1) & (kGlass - 1)) * kGlass;
            const auto& a = pGlass[top + left];
            const auto& b = pGlass[top + right];
            const auto& c = pGlass[bottom + left];
            const auto& d = pGlass[bottom + right];
            const float wa = (1 - fu) * (1 - fv);
            const float wb = fu * (1 - fv);
            const float wc = (1 - fu) * fv;
            const float wd = fu * fv;
            const float distance = pPoint->radius - ring;
            const float shine = (1.12f - 0.5f * pPoint->radius * pPoint->radius +
                                        ringLight * std::max(0.0f, 1 - distance * distance * 60)) *
                    pPoint->edge;
            const auto channel = [&](int i, float gain) {
                return static_cast<int>(std::min(255.0f * pPoint->edge,
                        (a[i] * wa + b[i] * wb + c[i] * wc + d[i] * wd) * gain * shine));
            };
            pLine[column] = qRgba(channel(0, red),
                    channel(1, green),
                    channel(2, blue),
                    static_cast<int>(255 * pPoint->edge));
        }
    }
    return image;
}

} // namespace candilix
