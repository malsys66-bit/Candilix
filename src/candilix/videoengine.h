#pragma once

#include <QElapsedTimer>
#include <QImage>
#include <QMutex>
#include <QObject>
#include <QPixmap>
#include <QPointer>
#include <QThread>
#include <QTimer>
#include <QWaitCondition>
#include <atomic>
#include <memory>
#include <vector>

#include "candilix/cdgdecoder.h"
#include "candilix/kaleidoscope.h"
#include "candilix/messagecard.h"
#include "candilix/videotransition.h"
#include "control/pollingcontrolproxy.h"
#include "preferences/usersettings.h"
#include "track/track_decl.h"

class ControlPushButton;
class QPainter;
class QScreen;

namespace candilix {

class VideoOutputWindow;

/// Draws the video or the karaoke lyrics of one song in the background and
/// follows the time of its deck. A song without pictures gets a kaleidoscope
/// if that is wanted.
class VideoThread : public QThread {
    Q_OBJECT
  public:
    explicit VideoThread(const QString& path);
    ~VideoThread() override;

    void setTime(double seconds);
    /// The newest picture, and the same picture made small for the preview.
    void images(QImage* pFull, QImage* pPreview) const;

    /// Lyrics are made in the size in which they are shown, so that the window
    /// doesn't have to enlarge them. An empty size: not shown there.
    void setLyricsSize(bool preview, const QSize& size);
    /// Whether to draw a kaleidoscope for a song without pictures
    void setKaleidoscope(bool enabled);
    void setLevels(const MusicLevels& levels);
    bool isKaleidoscope() const {
        return m_isKaleidoscope;
    }
    bool isKaraoke() const {
        return m_isKaraoke;
    }

  signals:
    void newImage();

  protected:
    void run() override;

  private:
    void runVideo();
    void runKaraoke(CdgDecoder* pDecoder);
    void runKaleidoscope();

    const QString m_path;
    std::atomic<bool> m_isKaraoke = false;
    std::atomic<bool> m_isKaleidoscope = false;
    bool m_kaleidoscope = false; // wanted
    MusicLevels m_levels;
    QSize m_sizes[2]; // full, preview
    mutable QMutex m_mutex;
    QWaitCondition m_changed;
    double m_time = 0;
    bool m_timeChanged = true;
    bool m_quit = false;
    QImage m_full;
    QImage m_preview;
};

/// Knows what each deck shows, mixes the pictures the way the volume and
/// crossfader mix the sound, and owns the window on the second display.
class VideoEngine : public QObject {
    Q_OBJECT
  public:
    explicit VideoEngine(UserSettingsPointer pConfig, QObject* pParent = nullptr);
    ~VideoEngine() override;
    static VideoEngine* instance() {
        return s_pInstance;
    }

    void paint(QPainter* pPainter, const QRect& rect, bool preview) const;

    /// The display chosen by the user, else one that isn't showing the main
    /// window, else nullptr if there is only one display.
    QScreen* outputScreen() const;
    void chooseScreen(QScreen* pScreen);
    bool outputEnabled() const;
    void setOutputEnabled(bool enabled);
    /// Asks Windows to use the second display as an extended desktop.
    static void extendDesktop();

    VideoTransition transition() const;
    void setTransition(VideoTransition transition);
    /// A kaleidoscope for songs without video while the second display is on
    bool kaleidoscopeEnabled() const;
    void setKaleidoscopeEnabled(bool enabled);

    const QList<Message>& messages() const {
        return m_messages;
    }
    void setMessages(const QList<Message>& messages);
    /// Shows a message until it is taken off again with -1
    void showMessage(int index);
    int shownMessage() const {
        return m_messageOn ? m_shownMessage : -1;
    }

  signals:
    void updated();
    void outputChanged();
    void messagesChanged();

  private slots:
    void slotTrackChanged(const QString& group, TrackPointer pNewTrack);
    void slotTick();
    void slotScreensChanged();

  private:
    struct Deck {
        explicit Deck(const QString& group);
        QString group;
        PollingControlProxy play;
        PollingControlProxy position;
        PollingControlProxy samples;
        PollingControlProxy sampleRate;
        PollingControlProxy volume;
        PollingControlProxy orientation;
        bool loaded = false;
        TrackPointer pTrack;
        QString title;
        QString artist;
        std::unique_ptr<VideoThread> pVideo;
        double weight = 0;
        // The deck tells its position only about 15 times a second. Between
        // that, the time is worked out, or pictures would not move smoothly.
        double lastSeconds = 0;
        double shownSeconds = 0;
        QElapsedTimer sincePosition;
        double smoothSeconds(double seconds, double rate);
        PollingControlProxy rateRatio;
    };

    void updateOutputWindow();
    void paintDeck(QPainter* pPainter, const QRect& rect, const Deck& deck, bool preview) const;
    void paintSongs(QPainter* pPainter, const QRect& rect, bool preview) const;
    VideoTransition currentTransition() const;
    void tickMessages();
    void paintKaleidoscope(
            QPainter* pPainter, const QRect& rect, const Deck& deck, const QImage& image) const;
    void paintIdle(QPainter* pPainter, const QRect& rect, const QString& title) const;

    static VideoEngine* s_pInstance;
    const UserSettingsPointer m_pConfig;
    std::vector<std::unique_ptr<Deck>> m_decks;
    PollingControlProxy m_crossfader;
    std::unique_ptr<ControlPushButton> m_pOutput;
    std::unique_ptr<VideoOutputWindow> m_pWindow;
    QTimer m_timer;
    QString m_lastLoaded;
    bool m_newImage = true;
    VideoTransition m_transition = VideoTransition::Fade;
    VideoTransition m_randomTransition = VideoTransition::Wipe;
    bool m_mixing = false;
    bool m_kaleidoscope = true;

    QList<Message> m_messages;
    int m_shownMessage = -1;
    bool m_messageOn = false;
    double m_messageProgress = 0; // 1: the shown message covers everything
    int m_betweenMessage = -1;    // for the change between two songs
    bool m_betweenOn = false;
    double m_messageSeconds = 0;
    QElapsedTimer m_messageClock;
    mutable MessageCard m_card;
    mutable QSize m_paintedSizes[2];
};

} // namespace candilix
