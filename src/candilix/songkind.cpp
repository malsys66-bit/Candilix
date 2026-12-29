#include "candilix/songkind.h"

#include <QTimer>
#include <thread>
#include <utility>

#include "candilix/filesearch.h"
#include "candilix/karaokefiles.h"
#include "moc_songkind.cpp"

namespace candilix {

namespace {
constexpr int kMaxKnown = 200000;
bool s_lightSkin = false;
} // namespace

void setLightSkin(bool light) {
    s_lightSkin = light;
}

QColor songColour(SongKind kind) {
    if (s_lightSkin) {
        switch (kind) {
        case SongKind::Music:
            return QColor(0x0B, 0x6B, 0x2B);
        case SongKind::Karaoke:
            return QColor(0x80, 0x5C, 0x00);
        case SongKind::Video:
            return QColor(0xB8, 0x12, 0x1F);
        case SongKind::None:
            return {};
        }
    }
    switch (kind) {
    case SongKind::Music:
        return QColor(0x5B, 0xE3, 0x7D);
    case SongKind::Karaoke:
        return QColor(0xFF, 0xD9, 0x3B);
    case SongKind::Video:
        return QColor(0xFF, 0x5F, 0x5F);
    case SongKind::None:
        break;
    }
    return {};
}

SongKind kindFromName(const QString& path) {
    if (isKaraokeContainer(path)) {
        return SongKind::Karaoke;
    }
    if (isVideoFile(path)) {
        // Karaoke videos can only be told by their name
        return path.mid(path.lastIndexOf(QLatin1Char('/')) + 1)
                               .contains(QLatin1String("karaoke"), Qt::CaseInsensitive)
                ? SongKind::Karaoke
                : SongKind::Video;
    }
    return SongKind::Music;
}

SongKinds* SongKinds::instance() {
    // Never deleted, because a search may still be waiting for a drive
    static auto* s_pInstance = new SongKinds();
    return s_pInstance;
}

SongKind SongKinds::kind(const QString& path) {
    if (path.isEmpty()) {
        return SongKind::None;
    }
    const SongKind byName = kindFromName(path);
    if (byName != SongKind::Music) {
        return byName;
    }
    const auto it = m_known.constFind(path);
    if (it != m_known.constEnd()) {
        return it.value();
    }
    if (m_known.size() > kMaxKnown) {
        m_known.clear();
    }
    m_known.insert(path, SongKind::Music);
    m_waiting.append(path);
    if (!m_busy) {
        m_busy = true;
        QTimer::singleShot(30, this, &SongKinds::lookUp);
    }
    return SongKind::Music;
}

void SongKinds::lookUp() {
    std::thread([this, paths = std::exchange(m_waiting, {})] {
        QStringList karaoke;
        for (const QString& path : paths) {
            if (!findCdg(path).isEmpty()) {
                karaoke.append(path);
            }
        }
        QMetaObject::invokeMethod(
                this,
                [this, karaoke] {
                    for (const QString& path : karaoke) {
                        m_known.insert(path, SongKind::Karaoke);
                    }
                    m_busy = !m_waiting.isEmpty();
                    if (m_busy) {
                        lookUp();
                    }
                    if (!karaoke.isEmpty()) {
                        emit changed();
                    }
                },
                Qt::QueuedConnection);
    }).detach();
}

} // namespace candilix
