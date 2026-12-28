#pragma once

#include <QRect>
#include <functional>

class QPainter;
class QString;

namespace candilix {

/// How the picture of one deck changes to that of the other. The numbers are
/// saved in the settings.
enum class VideoTransition {
    Fade = 0,
    Wipe,
    Push,
    Circle,
    Blinds,
    Doors,
    Tiles,
    Zoom,
    Spin,
    Pixels,
    Last = Pixels,
    Random = 100,
};

QString transitionName(VideoTransition transition);

/// Draws a picture into the rectangle, with the painter as it is
using DrawPicture = std::function<void(QPainter*, const QRect&)>;

/// Draws both pictures. `progress` is 0 when only the first is seen and 1 when
/// only the second is seen. It follows the crossfader, also backwards.
void drawTransition(QPainter* pPainter,
        const QRect& rect,
        VideoTransition transition,
        double progress,
        const DrawPicture& first,
        const DrawPicture& second);

} // namespace candilix
