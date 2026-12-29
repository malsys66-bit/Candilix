#pragma once

#include <QColor>
#include <QHash>
#include <QObject>
#include <QStringList>

namespace candilix {

enum class SongKind {
    None, // a folder, or not a song
    Music,
    Karaoke,
    Video,
};

/// Green for music, yellow for karaoke, red for videos
QColor songColour(SongKind kind);

/// Darker shades for a light skin
void setLightSkin(bool light);

/// Decides by the name alone. A sound file may still have lyrics in a .cdg
/// file next to it.
SongKind kindFromName(const QString& path);

/// Knows which songs are music, karaoke or video. It never waits for a drive:
/// a new sound file counts as music until the search for its lyrics has ended
/// in the background, and then changed() is sent.
class SongKinds : public QObject {
    Q_OBJECT
  public:
    static SongKinds* instance();
    SongKind kind(const QString& path);

  signals:
    void changed();

  private:
    SongKinds() = default;
    void lookUp();

    QHash<QString, SongKind> m_known;
    QStringList m_waiting;
    bool m_busy = false;
};

} // namespace candilix
