#include "candilix/messagecard.h"

#include <QApplication>
#include <QFontDatabase>
#include <QFontMetricsF>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLinearGradient>
#include <QObject>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QRandomGenerator>
#include <QTextLayout>
#include <QtMath>
#include <algorithm>
#include <cmath>
#include <memory>

namespace candilix {

namespace {

const QColor kGold(0xE9, 0xC4, 0x6A);
constexpr std::size_t kKeep = 10;

struct Look {
    QString font;
    QColor headline;
    QColor line;
    QColor shadow;
    double size;      // of the headline, as a part of the height
    bool capitals;
};

Look lookOf(Occasion occasion) {
    const QString script = QStringLiteral("Great Vibes");
    const QString round = QStringLiteral("Pacifico");
    const QString tall = QStringLiteral("Bebas Neue");
    switch (occasion) {
    case Occasion::Birthday:
        return {round, Qt::white, QColor(0xFF, 0xE4, 0x8A), QColor(60, 0, 60, 170), 0.17, false};
    case Occasion::Engagement:
        return {script, Qt::white, QColor(0xFF, 0xE9, 0xD6), QColor(90, 20, 40, 150), 0.23, false};
    case Occasion::Wedding:
        return {script,
                QColor(0x7A, 0x5A, 0x2E),
                QColor(0x6B, 0x5B, 0x4E),
                QColor(255, 255, 255, 200),
                0.23,
                false};
    case Occasion::Anniversary:
        return {script, kGold, QColor(0xFF, 0xF1, 0xD0), QColor(0, 0, 0, 170), 0.23, false};
    case Occasion::NewYear:
        return {tall, kGold, Qt::white, QColor(0, 0, 0, 190), 0.25, true};
    case Occasion::Venue:
        return {tall, Qt::white, QColor(0xFF, 0xA9, 0x4D), QColor(0, 0, 0, 200), 0.25, true};
    case Occasion::Party:
        return {round, Qt::white, QColor(0xFF, 0xD9, 0xA8), QColor(40, 10, 0, 180), 0.17, false};
    case Occasion::Picture:
        break;
    }
    return {tall, Qt::white, QColor(0xFF, 0xC9, 0x8A), QColor(0, 0, 0, 220), 0.22, true};
}

void glow(QPainter* pPainter, const QPointF& centre, double radius, QColor colour, double strength) {
    QRadialGradient gradient(centre, radius);
    colour.setAlphaF(static_cast<float>(strength));
    gradient.setColorAt(0, colour);
    colour.setAlphaF(static_cast<float>(strength * 0.45));
    gradient.setColorAt(0.45, colour);
    colour.setAlphaF(0);
    gradient.setColorAt(1, colour);
    pPainter->fillRect(QRectF(centre.x() - radius, centre.y() - radius, 2 * radius, 2 * radius),
            gradient);
}

/// Soft round lights, out of focus
void bokeh(QPainter* pPainter,
        const QSizeF& size,
        QRandomGenerator* pRandom,
        int count,
        const QList<QColor>& colours,
        double strength) {
    for (int i = 0; i < count; ++i) {
        const QPointF centre(pRandom->generateDouble() * size.width(),
                pRandom->generateDouble() * size.height());
        const double radius = size.height() * (0.015 + 0.06 * pRandom->generateDouble());
        QColor colour = colours.at(pRandom->bounded(static_cast<int>(colours.size())));
        const double alpha = strength * (0.3 + 0.7 * pRandom->generateDouble());
        QRadialGradient gradient(centre, radius);
        colour.setAlphaF(static_cast<float>(alpha * 0.6));
        gradient.setColorAt(0, colour);
        gradient.setColorAt(0.8, colour);
        colour.setAlphaF(static_cast<float>(alpha));
        gradient.setColorAt(0.9, colour);
        colour.setAlphaF(0);
        gradient.setColorAt(1, colour);
        pPainter->setPen(Qt::NoPen);
        pPainter->setBrush(gradient);
        pPainter->drawEllipse(centre, radius, radius);
    }
}

void beam(QPainter* pPainter, const QPointF& from, double angle, double length, double spread, QColor colour) {
    pPainter->save();
    pPainter->translate(from);
    pPainter->rotate(angle);
    QLinearGradient gradient(0, 0, 0, length);
    colour.setAlpha(120);
    gradient.setColorAt(0, colour);
    colour.setAlpha(0);
    gradient.setColorAt(1, colour);
    pPainter->setPen(Qt::NoPen);
    // Several widths on top of each other make soft edges
    for (int i = 1; i <= 5; ++i) {
        pPainter->setOpacity(0.3);
        pPainter->setBrush(gradient);
        const double width = spread * i / 5;
        pPainter->drawPolygon(QPolygonF({QPointF(-width * 0.06, 0),
                QPointF(width * 0.06, 0),
                QPointF(width, length),
                QPointF(-width, length)}));
    }
    pPainter->restore();
}

void balloon(QPainter* pPainter, const QPointF& centre, double size, const QColor& colour) {
    pPainter->setPen(QPen(QColor(255, 255, 255, 110), size * 0.02));
    QPainterPath string(centre + QPointF(0, size * 0.62));
    string.cubicTo(centre + QPointF(size * 0.25, size * 1.1),
            centre + QPointF(-size * 0.25, size * 1.6),
            centre + QPointF(size * 0.05, size * 2.4));
    pPainter->setBrush(Qt::NoBrush);
    pPainter->drawPath(string);
    pPainter->setPen(Qt::NoPen);
    pPainter->setBrush(colour.darker(125));
    pPainter->drawPolygon(QPolygonF({centre + QPointF(0, size * 0.56),
            centre + QPointF(size * 0.07, size * 0.67),
            centre + QPointF(-size * 0.07, size * 0.67)}));
    QRadialGradient gradient(centre + QPointF(-size * 0.17, -size * 0.22), size * 0.85);
    gradient.setColorAt(0, colour.lighter(165));
    gradient.setColorAt(0.35, colour);
    gradient.setColorAt(1, colour.darker(175));
    pPainter->setBrush(gradient);
    pPainter->drawEllipse(centre, size * 0.48, size * 0.58);
    pPainter->setBrush(QColor(255, 255, 255, 120));
    pPainter->save();
    pPainter->translate(centre + QPointF(-size * 0.2, -size * 0.3));
    pPainter->rotate(-35);
    pPainter->drawEllipse(QPointF(0, 0), size * 0.05, size * 0.12);
    pPainter->restore();
}

QPainterPath heart(double size) {
    QPainterPath path(QPointF(0, size * 0.42));
    path.cubicTo(-size * 0.75, -size * 0.05, -size * 0.38, -size * 0.62, 0, -size * 0.2);
    path.cubicTo(size * 0.38, -size * 0.62, size * 0.75, -size * 0.05, 0, size * 0.42);
    return path;
}

void rose(QPainter* pPainter, const QPointF& centre, double size, const QColor& colour) {
    pPainter->setPen(Qt::NoPen);
    for (int ring = 0; ring < 4; ++ring) {
        const int petals = 7 - ring;
        const double radius = size * (0.36 - 0.095 * ring);
        const double petal = size * (0.27 - 0.045 * ring);
        for (int i = 0; i < petals; ++i) {
            const double angle = (i + ring * 0.5) * 2 * M_PI / petals;
            const QPointF at = centre + QPointF(std::cos(angle), std::sin(angle)) * radius;
            QRadialGradient gradient(at, petal);
            gradient.setColorAt(0, colour.darker(108 + ring * 9));
            gradient.setColorAt(0.75, colour.lighter(104));
            gradient.setColorAt(1, colour.darker(112));
            pPainter->setBrush(gradient);
            pPainter->drawEllipse(at, petal, petal * 0.92);
        }
    }
    pPainter->setBrush(colour.darker(150));
    pPainter->drawEllipse(centre, size * 0.07, size * 0.07);
}

void leaf(QPainter* pPainter, const QPointF& from, double angle, double size, const QColor& colour) {
    pPainter->save();
    pPainter->translate(from);
    pPainter->rotate(angle);
    QPainterPath path;
    path.cubicTo(size * 0.35, -size * 0.32, size * 0.8, -size * 0.2, size, 0);
    path.cubicTo(size * 0.8, size * 0.2, size * 0.35, size * 0.32, 0, 0);
    QLinearGradient gradient(0, -size * 0.2, 0, size * 0.2);
    gradient.setColorAt(0, colour.lighter(125));
    gradient.setColorAt(1, colour.darker(115));
    pPainter->setPen(Qt::NoPen);
    pPainter->setBrush(gradient);
    pPainter->drawPath(path);
    pPainter->setPen(QPen(colour.lighter(150), size * 0.012));
    pPainter->drawLine(QPointF(0, 0), QPointF(size * 0.92, 0));
    pPainter->restore();
}

/// Flowers for the top left corner; the painter is turned for the others
void flowers(QPainter* pPainter, double height, const QList<QColor>& colours, const QColor& green) {
    const double unit = height * 0.2;
    const double leaves[][3] = {{1.0, 0.25, 5}, {0.3, 1.0, 85}, {1.3, 0.35, -8}, {0.4, 1.35, 100}, {0.9, 0.7, 40}, {0.65, 0.85, 55}, {1.6, 0.2, 12}, {0.2, 1.65, 78}, {0.75, 0.75, 22}};
    for (const auto& item : leaves) {
        leaf(pPainter, QPointF(item[0], item[1]) * unit, item[2], unit * 0.8, green);
    }
    rose(pPainter, QPointF(0.3, 0.35) * unit, unit * 1.15, colours.at(0));
    rose(pPainter, QPointF(1.15, 0.3) * unit, unit * 0.85, colours.at(1));
    rose(pPainter, QPointF(0.32, 1.2) * unit, unit * 0.8, colours.at(1));
    rose(pPainter, QPointF(0.95, 0.95) * unit, unit * 0.55, colours.at(2));
    rose(pPainter, QPointF(1.75, 0.2) * unit, unit * 0.45, colours.at(2));
    rose(pPainter, QPointF(0.2, 1.8) * unit, unit * 0.42, colours.at(2));
}

void ring(QPainter* pPainter, const QPointF& centre, double radius, bool stone) {
    QConicalGradient gradient(centre, 35);
    for (int i = 0; i <= 8; ++i) {
        gradient.setColorAt(i / 8.0, i % 2 ? QColor(0xFF, 0xF3, 0xC4) : QColor(0xC8, 0x94, 0x35));
    }
    pPainter->setBrush(Qt::NoBrush);
    pPainter->setPen(QPen(QBrush(gradient), radius * 0.17));
    pPainter->drawEllipse(centre, radius, radius);
    if (!stone) {
        return;
    }
    const double s = radius * 0.5;
    const QPointF top = centre - QPointF(0, radius * 1.5);
    const QPolygonF outline({top + QPointF(-s, 0),
            top + QPointF(-s * 0.55, -s * 0.45),
            top + QPointF(s * 0.55, -s * 0.45),
            top + QPointF(s, 0),
            top + QPointF(0, s * 1.05)});
    glow(pPainter, top, radius * 1.4, Qt::white, 0.6);
    QLinearGradient light(top - QPointF(s, s), top + QPointF(s, s));
    light.setColorAt(0, Qt::white);
    light.setColorAt(0.5, QColor(0xBF, 0xE6, 0xFF));
    light.setColorAt(1, QColor(0xF2, 0xFB, 0xFF));
    pPainter->setPen(QPen(QColor(120, 160, 190), radius * 0.02));
    pPainter->setBrush(light);
    pPainter->drawPolygon(outline);
    pPainter->drawPolyline(QPolygonF(QVector<QPointF>{top + QPointF(-s, 0), top + QPointF(s, 0)}));
    pPainter->drawPolyline(QPolygonF({top + QPointF(-s * 0.55, -s * 0.45),
            top + QPointF(-s * 0.35, 0),
            top + QPointF(0, s * 1.05),
            top + QPointF(s * 0.35, 0),
            top + QPointF(s * 0.55, -s * 0.45)}));
}

void frame(QPainter* pPainter, const QRectF& rect, const QColor& colour, double height) {
    pPainter->setBrush(Qt::NoBrush);
    pPainter->setPen(QPen(colour, height * 0.005));
    pPainter->drawRect(rect);
    pPainter->setPen(QPen(colour, height * 0.0018));
    const double gap = height * 0.013;
    pPainter->drawRect(rect.adjusted(gap, gap, -gap, -gap));
}

void drawBackground(QPainter* pPainter, const QSize& size, const Message& message) {
    const double w = size.width();
    const double h = size.height();
    const QRectF all(0, 0, w, h);
    QRandomGenerator random(static_cast<quint32>(message.occasion) * 77 + 5);
    QLinearGradient sky(0, 0, 0, h);
    switch (message.occasion) {
    case Occasion::Venue: {
        sky.setColorAt(0, QColor(0x08, 0x08, 0x12));
        sky.setColorAt(0.65, QColor(0x1E, 0x12, 0x30));
        sky.setColorAt(1, QColor(0x08, 0x06, 0x0E));
        pPainter->fillRect(all, sky);
        glow(pPainter, {w * 0.5, h * 0.95}, w * 0.5, QColor(0xFF, 0x6A, 0x1A), 0.45);
        glow(pPainter, {w * 0.12, h * 0.75}, w * 0.3, QColor(0x8A, 0x2B, 0xE2), 0.4);
        glow(pPainter, {w * 0.88, h * 0.75}, w * 0.3, QColor(0x1E, 0x8F, 0xE0), 0.4);
        const QColor colours[] = {QColor(0xFF, 0x8C, 0x24), QColor(0xB0, 0x4C, 0xFF), QColor(0x3C, 0xB4, 0xFF), QColor(0xFF, 0x4F, 0x7B)};
        for (int i = 0; i < 9; ++i) {
            const double x = w * (0.06 + 0.11 * i);
            const double angle = (i % 2 ? 1 : -1) * (10 + 5 * (i % 4)) + (4 - i) * 3;
            beam(pPainter, {x, -h * 0.01}, angle, h * 1.05, h * 0.11, colours[i % 4]);
            glow(pPainter, {x, h * 0.012}, h * 0.05, colours[i % 4], 0.95);
            glow(pPainter, {x, h * 0.012}, h * 0.022, Qt::white, 1);
        }
        // The dance floor
        QLinearGradient floor(0, h * 0.86, 0, h);
        floor.setColorAt(0, QColor(0, 0, 0, 0));
        floor.setColorAt(1, QColor(0, 0, 0, 170));
        pPainter->fillRect(all, floor);
        // People with their hands up
        QPainterPath crowd;
        crowd.addRect(0, h * 0.965, w, h * 0.05);
        for (double x = -h * 0.02; x < w + h * 0.05; x += h * 0.056) {
            const double y = h * (0.915 + 0.025 * random.generateDouble());
            const double head = h * (0.018 + 0.004 * random.generateDouble());
            crowd.addEllipse(QPointF(x, y), head, head * 1.18);
            crowd.addRoundedRect(QRectF(x - head * 1.9, y + head * 1.25, head * 3.8, h * 0.1), head, head);
            if (random.bounded(3) != 0) {
                const double lean = head * (random.generateDouble() - 0.5) * 2;
                for (const int side : {-1, 1}) {
                    if (random.bounded(4) == 0) {
                        continue;
                    }
                    QPainterPath arm(QPointF(x + side * head * 1.5, y + head * 1.8));
                    arm.lineTo(x + side * head * 2.1 + lean, y - head * 1.6);
                    QPainterPathStroker stroker;
                    stroker.setWidth(head * 0.75);
                    stroker.setCapStyle(Qt::RoundCap);
                    crowd = crowd.united(stroker.createStroke(arm));
                }
            }
        }
        pPainter->fillPath(crowd, QColor(0x05, 0x04, 0x09));
        break;
    }
    case Occasion::Birthday: {
        QLinearGradient colours(0, 0, w, h);
        colours.setColorAt(0, QColor(0x5B, 0x1F, 0xA8));
        colours.setColorAt(0.5, QColor(0xC2, 0x2E, 0x8D));
        colours.setColorAt(1, QColor(0xFF, 0x7A, 0x45));
        pPainter->fillRect(all, colours);
        glow(pPainter, {w / 2, h * 0.5}, w * 0.45, QColor(0xFF, 0xB3, 0xD9), 0.35);
        bokeh(pPainter, size, &random, 26, {Qt::white, QColor(0xFF, 0xE0, 0x8A)}, 0.18);
        // Bunting along the top
        const QColor flags[] = {QColor(0xFF, 0xD1, 0x3B), QColor(0x3F, 0xD0, 0xC9), QColor(0xFF, 0x5C, 0x8A), QColor(0xFF, 0xFF, 0xFF), QColor(0x7C, 0x8C, 0xFF)};
        const auto cord = [w, h](double x) {
            const double part = std::fmod(x / w * 3, 1.0);
            return h * (0.012 + 0.27 * part * (1 - part));
        };
        const int count = 27;
        for (int i = 0; i < count; ++i) {
            const double x = w * (i + 0.5) / count;
            const double half = w / count * 0.4;
            pPainter->setPen(Qt::NoPen);
            pPainter->setBrush(flags[i % 5]);
            pPainter->drawPolygon(QPolygonF({QPointF(x - half, cord(x - half)),
                    QPointF(x + half, cord(x + half)),
                    QPointF(x, cord(x) + half * 2.3)}));
        }
        QPolygonF line;
        for (int i = 0; i <= 120; ++i) {
            line << QPointF(w * i / 120, cord(w * i / 120.001));
        }
        pPainter->setPen(QPen(QColor(255, 255, 255, 200), h * 0.004));
        pPainter->drawPolyline(line);
        const double balloons[][4] = {{0.07, 0.42, 0.24, 0}, {0.155, 0.6, 0.2, 1}, {0.035, 0.7, 0.19, 2}, {0.93, 0.42, 0.24, 1}, {0.85, 0.6, 0.2, 3}, {0.965, 0.7, 0.19, 0}, {0.125, 0.85, 0.17, 3}, {0.88, 0.86, 0.17, 2}};
        const QColor shades[] = {QColor(0xFF, 0x3F, 0x6E), QColor(0xFF, 0xB5, 0x1F), QColor(0x25, 0xB8, 0xD8), QColor(0x8B, 0x5C, 0xF6)};
        for (const auto& b : balloons) {
            balloon(pPainter, {w * b[0], h * b[1]}, h * b[2], shades[static_cast<int>(b[3])]);
        }
        break;
    }
    case Occasion::Engagement: {
        QLinearGradient colours(0, 0, w, h);
        colours.setColorAt(0, QColor(0x6E, 0x24, 0x45));
        colours.setColorAt(0.5, QColor(0xC2, 0x5E, 0x72));
        colours.setColorAt(1, QColor(0xE9, 0xA5, 0x85));
        pPainter->fillRect(all, colours);
        bokeh(pPainter, size, &random, 90, {QColor(0xFF, 0xE8, 0xC8), QColor(0xFF, 0xC4, 0xCF), kGold}, 0.4);
        glow(pPainter, {w / 2, h * 0.22}, h * 0.42, QColor(0xFF, 0xF3, 0xD6), 0.6);
        const double radius = h * 0.095;
        ring(pPainter, {w / 2 + radius * 0.75, h * 0.25}, radius, false);
        ring(pPainter, {w / 2 - radius * 0.55, h * 0.235}, radius * 0.9, true);
        break;
    }
    case Occasion::Wedding: {
        sky.setColorAt(0, QColor(0xFF, 0xFC, 0xF6));
        sky.setColorAt(1, QColor(0xF6, 0xE6, 0xDC));
        pPainter->fillRect(all, sky);
        bokeh(pPainter, size, &random, 45, {QColor(0xF3, 0xD3, 0xC8), QColor(0xF0, 0xDF, 0xB8), Qt::white}, 0.5);
        frame(pPainter, all.adjusted(h * 0.055, h * 0.055, -h * 0.055, -h * 0.055), QColor(0xC9, 0xA2, 0x5B), h);
        const QList<QColor> pinks = {QColor(0xF2, 0xBF, 0xBB), QColor(0xFF, 0xF1, 0xE8), QColor(0xE3, 0x9A, 0x9C)};
        const QColor green(0x9D, 0xB3, 0x92);
        flowers(pPainter, h, pinks, green);
        pPainter->save();
        pPainter->translate(w, h);
        pPainter->rotate(180);
        flowers(pPainter, h, pinks, green);
        pPainter->restore();
        break;
    }
    case Occasion::Anniversary: {
        QRadialGradient colours(QPointF(w / 2, h * 0.45), w * 0.62);
        colours.setColorAt(0, QColor(0x7A, 0x14, 0x2C));
        colours.setColorAt(1, QColor(0x1E, 0x04, 0x0C));
        pPainter->fillRect(all, colours);
        bokeh(pPainter, size, &random, 85, {kGold, QColor(0xFF, 0xE9, 0xB8), QColor(0xC8, 0x5A, 0x4A)}, 0.32);
        frame(pPainter, all.adjusted(h * 0.055, h * 0.055, -h * 0.055, -h * 0.055), kGold, h);
        pPainter->setPen(Qt::NoPen);
        QLinearGradient gold(0, -h * 0.07, 0, h * 0.07);
        gold.setColorAt(0, QColor(0xFF, 0xF0, 0xBF));
        gold.setColorAt(1, QColor(0xC2, 0x8E, 0x32));
        pPainter->setBrush(gold);
        for (const int side : {-1, 1}) {
            pPainter->save();
            pPainter->translate(w / 2 + side * h * 0.055, h * 0.21 + (side > 0 ? h * 0.02 : 0));
            pPainter->rotate(side * 12);
            pPainter->drawPath(heart(h * (side > 0 ? 0.13 : 0.17)));
            pPainter->restore();
        }
        break;
    }
    case Occasion::NewYear: {
        sky.setColorAt(0, QColor(0x05, 0x07, 0x1A));
        sky.setColorAt(0.7, QColor(0x15, 0x1B, 0x4A));
        sky.setColorAt(1, QColor(0x3A, 0x22, 0x55));
        pPainter->fillRect(all, sky);
        pPainter->setPen(Qt::NoPen);
        for (int i = 0; i < 160; ++i) {
            pPainter->setBrush(QColor(255, 255, 255, 60 + random.bounded(160)));
            const double radius = h * (0.0006 + 0.0016 * random.generateDouble());
            pPainter->drawEllipse(QPointF(random.generateDouble() * w, random.generateDouble() * h * 0.8), radius, radius);
        }
        // A town at night
        QPainterPath town;
        QList<QPointF> windows;
        for (double x = 0; x < w;) {
            const double width = h * (0.05 + 0.08 * random.generateDouble());
            const double top = h * (0.82 + 0.12 * random.generateDouble());
            town.addRect(x, top, width + 1, h - top);
            for (double wx = x + h * 0.012; wx < x + width - h * 0.01; wx += h * 0.018) {
                for (double wy = top + h * 0.014; wy < h; wy += h * 0.022) {
                    if (random.bounded(5) < 2) {
                        windows.append({wx, wy});
                    }
                }
            }
            x += width;
        }
        pPainter->fillPath(town, QColor(0x07, 0x07, 0x14));
        for (const QPointF& window : std::as_const(windows)) {
            pPainter->fillRect(QRectF(window, QSizeF(h * 0.007, h * 0.01)), QColor(0xFF, 0xD5, 0x80, 190));
        }
        break;
    }
    case Occasion::Picture: {
        QImageReader reader(message.picture);
        reader.setAutoTransform(true);
        const QImage picture = reader.read();
        if (!picture.isNull()) {
            QSizeF shape(picture.size());
            shape.scale(size, Qt::KeepAspectRatioByExpanding);
            QRectF target(QPointF(0, 0), shape);
            target.moveCenter(all.center());
            pPainter->drawImage(target, picture);
            // Any picture must leave the text easy to read
            QLinearGradient shade(0, 0, 0, h);
            shade.setColorAt(0, QColor(0, 0, 0, 40));
            shade.setColorAt(0.5, QColor(0, 0, 0, 130));
            shade.setColorAt(1, QColor(0, 0, 0, 60));
            pPainter->fillRect(all, shade);
            break;
        }
        [[fallthrough]];
    }
    case Occasion::Party: {
        QLinearGradient colours(0, 0, w, h);
        colours.setColorAt(0, QColor(0x17, 0x18, 0x1D));
        colours.setColorAt(0.55, QColor(0x5A, 0x2A, 0x0E));
        colours.setColorAt(1, QColor(0xE8, 0x74, 0x14));
        pPainter->fillRect(all, colours);
        glow(pPainter, {w * 0.5, h * 0.45}, w * 0.42, QColor(0xFF, 0x8C, 0x24), 0.4);
        bokeh(pPainter, size, &random, 60, {QColor(0xFF, 0xB8, 0x70), QColor(0xFF, 0xE2, 0xB8), QColor(0xFF, 0x7A, 0x30)}, 0.3);
        break;
    }
    }
}

/// Breaks the text into lines that fit; returns the height
double layoutText(QTextLayout* pLayout, double width, double spacing) {
    QTextOption option(Qt::AlignHCenter);
    option.setWrapMode(QTextOption::WordWrap);
    pLayout->setTextOption(option);
    pLayout->beginLayout();
    double y = 0;
    while (true) {
        QTextLine line = pLayout->createLine();
        if (!line.isValid()) {
            break;
        }
        line.setLineWidth(width);
        line.setPosition(QPointF(0, y));
        y += line.height() * spacing;
    }
    pLayout->endLayout();
    return y;
}

void drawText(QPainter* pPainter, const QSize& size, const Message& message) {
    const Look look = lookOf(message.occasion);
    const double w = size.width();
    const double h = size.height();
    // Leave room for the pictures of the background
    double left = 0.09;
    double top = 0.08;
    double bottom = 0.92;
    switch (message.occasion) {
    case Occasion::Birthday:
        left = 0.21;
        top = 0.2;
        break;
    case Occasion::Wedding:
        left = 0.19;
        break;
    case Occasion::Engagement:
        top = 0.38;
        break;
    case Occasion::Anniversary:
        top = 0.32;
        left = 0.12;
        break;
    case Occasion::Venue:
    case Occasion::NewYear:
        bottom = 0.82;
        break;
    default:
        break;
    }
    const double width = w * (1 - 2 * left);
    const double room = h * (bottom - top);
    const QString headline = look.capitals ? message.headline.toUpper() : message.headline;

    QFont font(look.font);
    QFont lineFont(QStringLiteral("Open Sans"));
    lineFont.setWeight(QFont::DemiBold);
    double scale = 1;
    std::unique_ptr<QTextLayout> pHeadline;
    std::unique_ptr<QTextLayout> pLine;
    double headlineHeight = 0;
    double lineHeight = 0;
    double headlineLeft = 0;
    double lineLeft = 0;
    // Smaller until everything fits and no single word is wider than the room
    for (int attempt = 0; attempt < 30; ++attempt, scale *= 0.92) {
        font.setPixelSize(qMax(4, qRound(h * look.size * scale)));
        lineFont.setPixelSize(qMax(4, qRound(h * 0.062 * qMin(1.0, scale * 1.25))));
        pHeadline = std::make_unique<QTextLayout>(headline, font);
        pLine = std::make_unique<QTextLayout>(message.line, lineFont);
        headlineHeight = headline.isEmpty() ? 0 : layoutText(pHeadline.get(), width, 0.95);
        lineHeight = message.line.isEmpty() ? 0 : layoutText(pLine.get(), width, 1.05);
        double widest = 0;
        for (const QTextLayout* pLayout : {pHeadline.get(), pLine.get()}) {
            for (int i = 0; i < pLayout->lineCount(); ++i) {
                widest = qMax(widest, pLayout->lineAt(i).naturalTextWidth());
            }
        }
        // Lines of about the same length look better than one word alone
        for (QTextLayout* pLayout : {pHeadline.get(), pLine.get()}) {
            const int lines = pLayout->lineCount();
            const bool isHeadline = pLayout == pHeadline.get();
            double narrow = width;
            while (lines > 1 && narrow > width * 0.45) {
                layoutText(pLayout, narrow - width * 0.04, 1);
                if (pLayout->lineCount() > lines) {
                    break;
                }
                narrow -= width * 0.04;
            }
            const double height = layoutText(
                    pLayout, narrow, isHeadline ? (look.capitals ? 0.84 : 0.92) : 1.05);
            if (pLayout->text().isEmpty()) {
                continue;
            }
            (isHeadline ? headlineHeight : lineHeight) = height;
            (isHeadline ? headlineLeft : lineLeft) = w * left + (width - narrow) / 2;
        }
        if (headlineHeight + lineHeight <= room && widest <= width && pHeadline->lineCount() <= 3) {
            break;
        }
    }
    const double gap = headlineHeight > 0 && lineHeight > 0 ? h * 0.02 : 0;
    const double y = h * top + (room - headlineHeight - gap - lineHeight) / 2;
    const auto draw = [&](QTextLayout* pLayout, const QPointF& at, const QColor& colour, double offset) {
        QColor soft = look.shadow;
        soft.setAlpha(soft.alpha() / 3);
        for (const QPointF& shift : {QPointF(1, 1), QPointF(-1, 1), QPointF(0, 2), QPointF(2, 2)}) {
            pPainter->setPen(soft);
            pLayout->draw(pPainter, at + shift * offset);
        }
        pPainter->setPen(look.shadow);
        pLayout->draw(pPainter, at + QPointF(offset, offset));
        pPainter->setPen(colour);
        pLayout->draw(pPainter, at);
    };
    if (headlineHeight > 0) {
        draw(pHeadline.get(), {headlineLeft, y}, look.headline, h * 0.005);
    }
    if (lineHeight > 0) {
        draw(pLine.get(), {lineLeft, y + headlineHeight + gap}, look.line, h * 0.0025);
    }
}

double part(double value) {
    return value - std::floor(value);
}

/// Confetti, petals, sparks and fireworks
void drawMoving(QPainter* pPainter, const QSizeF& size, Occasion occasion, double seconds) {
    const double w = size.width();
    const double h = size.height();
    const auto number = [](int i, int which) {
        return part(std::sin(i * 127.1 + which * 311.7) * 43758.5453);
    };
    pPainter->setPen(Qt::NoPen);
    switch (occasion) {
    case Occasion::Birthday:
    case Occasion::Party: {
        const QColor colours[] = {QColor(0xFF, 0xD1, 0x3B), QColor(0x3F, 0xD0, 0xC9), QColor(0xFF, 0x5C, 0x8A), Qt::white, QColor(0xFF, 0x8C, 0x24)};
        for (int i = 0; i < 70; ++i) {
            const double speed = 0.05 + 0.07 * number(i, 1);
            const double y = part(number(i, 2) + seconds * speed) * 1.1 - 0.05;
            const double x = number(i, 3) + 0.015 * std::sin(seconds * (0.6 + number(i, 4)) + i);
            const double unit = h * (0.008 + 0.008 * number(i, 5));
            pPainter->save();
            pPainter->translate(w * x, h * y);
            pPainter->rotate(seconds * 90 * (number(i, 6) - 0.5) + i * 40);
            pPainter->scale(1, std::cos(seconds * (2 + 2 * number(i, 7)) + i));
            pPainter->fillRect(QRectF(-unit, -unit * 0.5, 2 * unit, unit), colours[i % 5]);
            pPainter->restore();
        }
        break;
    }
    case Occasion::Wedding:
    case Occasion::Engagement: {
        for (int i = 0; i < 34; ++i) {
            const double speed = 0.03 + 0.035 * number(i, 1);
            const double y = part(number(i, 2) + seconds * speed) * 1.1 - 0.05;
            const double x = number(i, 3) + 0.03 * std::sin(seconds * 0.5 * (0.6 + number(i, 4)) + i);
            const double unit = h * (0.009 + 0.01 * number(i, 5));
            pPainter->save();
            pPainter->translate(w * x, h * y);
            pPainter->rotate(seconds * 40 * (number(i, 6) - 0.5) + i * 50);
            pPainter->setBrush(occasion == Occasion::Wedding ? QColor(0xEE, 0xB4, 0xB2, 190)
                                                             : QColor(0xFF, 0xE3, 0xDC, 170));
            pPainter->drawEllipse(QPointF(0, 0), unit, unit * (0.35 + 0.3 * std::abs(std::sin(seconds + i))));
            pPainter->restore();
        }
        break;
    }
    case Occasion::NewYear: {
        const QColor colours[] = {kGold, QColor(0xFF, 0x6A, 0x5A), QColor(0x7A, 0xD7, 0xFF), QColor(0xD5, 0x8B, 0xFF), QColor(0x9C, 0xFF, 0xB0)};
        for (int k = 0; k < 5; ++k) {
            const double time = seconds / 3.4 + k * 0.2;
            const int turn = static_cast<int>(std::floor(time)) * 5 + k;
            const double age = part(time);
            const QPointF centre(w * (0.1 + 0.8 * number(turn, 1)), h * (0.12 + 0.3 * number(turn, 2)));
            const double reach = h * (0.13 + 0.12 * number(turn, 3)) * (1 - std::pow(1 - age, 3));
            QColor colour = colours[turn % 5];
            colour.setAlphaF(static_cast<float>(std::pow(1 - age, 1.4)));
            pPainter->setPen(QPen(colour, h * 0.0035, Qt::SolidLine, Qt::RoundCap));
            for (int i = 0; i < 34; ++i) {
                const double angle = i * 2 * M_PI / 34;
                const double length = reach * (i % 2 ? 1 : 0.65);
                const QPointF way(std::cos(angle), std::sin(angle));
                const QPointF fall(0, h * 0.06 * age * age);
                pPainter->drawLine(centre + way * length * 0.82 + fall, centre + way * length + fall);
            }
        }
        break;
    }
    default: {
        // Small lights that come and go
        for (int i = 0; i < 40; ++i) {
            const double bright = std::pow(std::abs(std::sin(seconds * (0.4 + 0.5 * number(i, 1)) + i)), 6);
            QColor colour = i % 3 ? QColor(0xFF, 0xE6, 0xB8) : QColor(0xFF, 0xA9, 0x4D);
            colour.setAlphaF(static_cast<float>(0.8 * bright));
            pPainter->setBrush(colour);
            const double unit = h * (0.002 + 0.0035 * number(i, 4));
            pPainter->drawEllipse(QPointF(w * number(i, 2), h * number(i, 3) * 0.85), unit, unit);
        }
        break;
    }
    }
}

} // namespace

QString occasionName(Occasion occasion) {
    switch (occasion) {
    case Occasion::Venue:
        return QObject::tr("Venue");
    case Occasion::Birthday:
        return QObject::tr("Birthday");
    case Occasion::Engagement:
        return QObject::tr("Engagement");
    case Occasion::Wedding:
        return QObject::tr("Wedding");
    case Occasion::Anniversary:
        return QObject::tr("Anniversary");
    case Occasion::NewYear:
        return QObject::tr("New Year");
    case Occasion::Party:
        return QObject::tr("Party / other");
    case Occasion::Picture:
        return QObject::tr("My own picture");
    }
    return {};
}

QString occasionText(Occasion occasion) {
    switch (occasion) {
    case Occasion::Birthday:
        return QObject::tr("Happy Birthday!");
    case Occasion::Engagement:
        return QObject::tr("She said yes!");
    case Occasion::Wedding:
        return QObject::tr("Mr & Mrs");
    case Occasion::Anniversary:
        return QObject::tr("Happy Anniversary");
    case Occasion::NewYear:
        return QObject::tr("Happy New Year");
    case Occasion::Party:
        return QObject::tr("Let's party!");
    default:
        return QObject::tr("Welcome");
    }
}

QList<Message> messagesFromJson(const QString& json) {
    QList<Message> messages;
    const auto array = QJsonDocument::fromJson(QByteArray::fromBase64(json.toLatin1())).array();
    for (const auto& value : array) {
        const QJsonObject object = value.toObject();
        Message message;
        message.occasion = static_cast<Occasion>(qBound(0,
                object.value(QLatin1String("occasion")).toInt(),
                static_cast<int>(Occasion::Last)));
        message.headline = object.value(QLatin1String("headline")).toString();
        message.line = object.value(QLatin1String("line")).toString();
        message.picture = object.value(QLatin1String("picture")).toString();
        message.betweenSongs = object.value(QLatin1String("between")).toBool(true);
        messages.append(message);
    }
    return messages;
}

QString messagesToJson(const QList<Message>& messages) {
    QJsonArray array;
    for (const Message& message : messages) {
        array.append(QJsonObject{{"occasion", static_cast<int>(message.occasion)},
                {"headline", message.headline},
                {"line", message.line},
                {"picture", message.picture},
                {"between", message.betweenSongs}});
    }
    // The settings file has one line per value, and spaces at the ends get lost
    return QString::fromLatin1(QJsonDocument(array).toJson(QJsonDocument::Compact).toBase64());
}

const QImage& MessageCard::finished(const Message& message, const QSize& size) {
    for (const Finished& card : m_finished) {
        if (card.size == size && card.message == message) {
            return card.image;
        }
    }
    QImage image(size, QImage::Format_RGB32);
    image.fill(Qt::black);
    {
        QPainter painter(&image);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform |
                QPainter::TextAntialiasing);
        drawBackground(&painter, size, message);
        painter.setOpacity(1);
        drawText(&painter, size, message);
    }
    if (m_finished.size() >= kKeep) {
        m_finished.erase(m_finished.begin());
    }
    m_finished.push_back({message, size, image});
    return m_finished.back().image;
}

void MessageCard::prepare(const Message& message, const QSize& size) {
    if (size.width() >= 16 && size.height() >= 9) {
        finished(message, size);
    }
}

void MessageCard::draw(
        QPainter* pPainter, const QRect& rect, const Message& message, double seconds) {
    if (rect.width() < 16 || rect.height() < 9) {
        pPainter->fillRect(rect, Qt::black);
        return;
    }
    pPainter->drawImage(rect, finished(message, rect.size()));
    pPainter->save();
    pPainter->setClipRect(rect, Qt::IntersectClip);
    pPainter->setRenderHint(QPainter::Antialiasing);
    pPainter->translate(rect.topLeft());
    drawMoving(pPainter, rect.size(), message.occasion, seconds);
    pPainter->restore();
}

} // namespace candilix
