#include "candilix/videotransition.h"

#include <QImage>
#include <QObject>
#include <QPainter>
#include <QPainterPath>
#include <QRegion>
#include <QtMath>
#include <cmath>

namespace candilix {

QString transitionName(VideoTransition transition) {
    switch (transition) {
    case VideoTransition::Fade:
        return QObject::tr("Fade");
    case VideoTransition::Wipe:
        return QObject::tr("Wipe");
    case VideoTransition::Push:
        return QObject::tr("Push");
    case VideoTransition::Circle:
        return QObject::tr("Circle");
    case VideoTransition::Blinds:
        return QObject::tr("Blinds");
    case VideoTransition::Doors:
        return QObject::tr("Doors");
    case VideoTransition::Tiles:
        return QObject::tr("Tiles");
    case VideoTransition::Zoom:
        return QObject::tr("Zoom");
    case VideoTransition::Spin:
        return QObject::tr("Spin");
    case VideoTransition::Pixels:
        return QObject::tr("Pixels");
    case VideoTransition::Random:
        return QObject::tr("A different one each time");
    }
    return {};
}

void drawTransition(QPainter* pPainter,
        const QRect& rect,
        VideoTransition transition,
        double progress,
        const DrawPicture& first,
        const DrawPicture& second) {
    if (progress <= 0) {
        first(pPainter, rect);
        return;
    }
    if (progress >= 1) {
        second(pPainter, rect);
        return;
    }
    const int width = rect.width();
    const int height = rect.height();
    const auto clipped = [&](const QRegion& region) {
        first(pPainter, rect);
        if (!region.isEmpty()) {
            pPainter->save();
            pPainter->setClipRegion(region, Qt::IntersectClip);
            second(pPainter, rect);
            pPainter->restore();
        }
    };
    pPainter->save();
    pPainter->setClipRect(rect, Qt::IntersectClip);
    switch (transition) {
    case VideoTransition::Wipe:
        clipped(QRect(rect.left(), rect.top(), qRound(width * progress), height));
        break;
    case VideoTransition::Push: {
        const int shift = qRound(width * progress);
        first(pPainter, rect.translated(-shift, 0));
        second(pPainter, rect.translated(width - shift, 0));
        break;
    }
    case VideoTransition::Circle: {
        const double radius = std::hypot(width, height) / 2 * progress;
        first(pPainter, rect);
        pPainter->save();
        QPainterPath path;
        path.addEllipse(QRectF(rect).center(), radius, radius);
        pPainter->setClipPath(path, Qt::IntersectClip);
        second(pPainter, rect);
        pPainter->restore();
        break;
    }
    case VideoTransition::Blinds: {
        constexpr int kBlinds = 12;
        QRegion region;
        for (int i = 0; i < kBlinds; ++i) {
            const int from = width * i / kBlinds;
            const int to = width * (i + 1) / kBlinds;
            region += QRect(rect.left() + from, rect.top(), qRound((to - from) * progress), height);
        }
        clipped(region);
        break;
    }
    case VideoTransition::Doors: {
        const int open = qRound(width * progress);
        clipped(QRect(rect.left() + (width - open) / 2, rect.top(), open, height));
        break;
    }
    case VideoTransition::Tiles: {
        constexpr int kColumns = 12;
        constexpr int kRows = 7;
        QRegion region;
        for (int i = 0; i < kColumns * kRows; ++i) {
            // Looks random, but is the same each time
            if ((i * 53 + 17) % (kColumns * kRows) < progress * kColumns * kRows) {
                const int x = i % kColumns;
                const int y = i / kColumns;
                const QPoint from(width * x / kColumns, height * y / kRows);
                const QPoint to(width * (x + 1) / kColumns, height * (y + 1) / kRows);
                region += QRect(from, to - QPoint(1, 1)).translated(rect.topLeft());
            }
        }
        clipped(region);
        break;
    }
    case VideoTransition::Zoom:
    case VideoTransition::Spin: {
        first(pPainter, rect);
        pPainter->save();
        const QPointF centre = QRectF(rect).center();
        pPainter->translate(centre);
        if (transition == VideoTransition::Spin) {
            pPainter->rotate(360 * (1 - progress));
        }
        pPainter->scale(progress, progress);
        pPainter->translate(-centre);
        second(pPainter, rect);
        pPainter->restore();
        break;
    }
    case VideoTransition::Pixels: {
        // Ever larger squares, then the other picture in ever smaller ones
        const double size = std::exp2(6.5 * std::sin(progress * M_PI)) * height / 1080;
        const auto& picture = progress < 0.5 ? first : second;
        if (size < 2) {
            picture(pPainter, rect);
            break;
        }
        QImage coarse(qMax(4, qRound(width / size)),
                qMax(3, qRound(height / size)),
                QImage::Format_RGB32);
        {
            QPainter painter(&coarse);
            painter.setRenderHint(QPainter::SmoothPixmapTransform);
            picture(&painter, coarse.rect());
        }
        pPainter->setRenderHint(QPainter::SmoothPixmapTransform, false);
        pPainter->drawImage(rect, coarse);
        break;
    }
    default:
        first(pPainter, rect);
        pPainter->setOpacity(progress);
        second(pPainter, rect);
        break;
    }
    pPainter->restore();
}

} // namespace candilix
