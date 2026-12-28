#include "candilix/videoengine.h"

#include <QApplication>
#include <QElapsedTimer>
#include <QFontMetrics>
#include <QIcon>
#include <QPainter>
#include <QProcess>
#include <QScreen>
#include <utility>

#include "candilix/karaokefiles.h"
#include "candilix/videodecoder.h"
#include "candilix/videooutputwindow.h"
#include "control/controlpushbutton.h"
#include "defs_urls.h"
#include "mixer/playerinfo.h"
#include "moc_videoengine.cpp"
#include "track/track.h"
#include "util/logger.h"

namespace candilix {

namespace {
const mixxx::Logger kLogger("Video");
constexpr int kNumDecks = 4;
constexpr int kTickMillis = 16;
// Lyrics change up to 300 times a second. Nobody can see that.
constexpr int kLyricsMillis = 40;
constexpr QSize kPreviewSize(800, 450);
const ConfigKey kScreenKey("[Candilix]", "video_screen");
const QColor kBackground(0x10, 0x11, 0x16);
const QColor kOrange(0xFF, 0x8C, 0x24);
} // namespace

VideoThread::VideoThread(const QString& path)
        : m_path(path) {
    setObjectName(QStringLiteral("Video"));
}

VideoThread::~VideoThread() {
    {
        const QMutexLocker lock(&m_mutex);
        m_quit = true;
        m_changed.wakeAll();
    }
    wait();
}

void VideoThread::setTime(double seconds) {
    const QMutexLocker lock(&m_mutex);
    if (m_time != seconds) {
        m_time = seconds;
        m_timeChanged = true;
        m_changed.wakeAll();
    }
}

void VideoThread::images(QImage* pFull, QImage* pPreview) const {
    const QMutexLocker lock(&m_mutex);
    if (pFull) {
        *pFull = m_full;
    }
    if (pPreview) {
        *pPreview = m_preview;
    }
}

void VideoThread::setLyricsSize(bool preview, const QSize& size) {
    const QMutexLocker lock(&m_mutex);
    if (m_sizes[preview] != size) {
        m_sizes[preview] = size;
        if (m_isKaraoke && !size.isEmpty()) {
            m_timeChanged = true;
            m_changed.wakeAll();
        }
    }
}

void VideoThread::run() {
    const QString cdgPath = findCdg(m_path);
    if (!cdgPath.isEmpty()) {
        CdgDecoder decoder;
        if (decoder.load(cdgPath)) {
            kLogger.info() << "Shows karaoke lyrics from" << cdgPath;
            runKaraoke(&decoder);
            return;
        }
    }
    if (isVideoFile(m_path)) {
        kLogger.info() << "Shows video from" << m_path;
        runVideo();
    }
}

void VideoThread::runKaraoke(CdgDecoder* pDecoder) {
    m_isKaraoke = true;
    QSize drawn[2];
    bool changed = true;
    QElapsedTimer sinceImage;
    while (true) {
        double time;
        QSize sizes[2];
        {
            QMutexLocker lock(&m_mutex);
            while (!m_quit && !m_timeChanged) {
                const qint64 left = sinceImage.isValid()
                        ? kLyricsMillis - sinceImage.elapsed()
                        : 0;
                if (!changed) {
                    m_changed.wait(&m_mutex);
                } else if (left <= 0 || !m_changed.wait(&m_mutex, static_cast<unsigned long>(left))) {
                    break;
                }
            }
            if (m_quit) {
                return;
            }
            time = m_time;
            m_timeChanged = false;
            sizes[0] = m_sizes[0];
            sizes[1] = m_sizes[1];
        }
        changed = pDecoder->seek(time) || changed || sizes[0] != drawn[0] || sizes[1] != drawn[1];
        if (!changed || (sinceImage.isValid() && sinceImage.elapsed() < kLyricsMillis)) {
            continue;
        }
        const QImage picture = pDecoder->image();
        QImage made[2];
        for (int i = 0; i < 2; ++i) {
            made[i] = sizes[i].isEmpty()
                    ? picture
                    : picture.scaled(sizes[i], Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
            drawn[i] = sizes[i];
        }
        {
            const QMutexLocker lock(&m_mutex);
            m_full = made[0];
            m_preview = made[1];
        }
        changed = false;
        sinceImage.start();
        emit newImage();
    }
}

void VideoThread::runVideo() {
    const auto pDecoder = VideoDecoder::open(m_path);
    if (!pDecoder) {
        kLogger.info() << "No pictures in" << m_path;
        return;
    }
    QImage next;
    double nextTime = 0;
    double shownTime = -1;
    bool haveNext = pDecoder->read(&next, &nextTime);
    while (true) {
        double time;
        {
            QMutexLocker lock(&m_mutex);
            while (!m_quit && !m_timeChanged) {
                m_changed.wait(&m_mutex);
            }
            if (m_quit) {
                return;
            }
            time = m_time;
            m_timeChanged = false;
        }
        // Jump after a hotcue, loop, seek or reverse play; else just read on
        const bool back = shownTime >= 0 && time < shownTime - 0.02;
        const bool farAhead = haveNext && time > nextTime + 2.0;
        if (back || farAhead) {
            if (!pDecoder->seek(time)) {
                continue;
            }
            haveNext = pDecoder->read(&next, &nextTime);
            shownTime = -1;
        }
        QImage show;
        // The first picture is shown even if it starts a little late
        while (haveNext && (nextTime <= time || shownTime < 0)) {
            show = next;
            shownTime = qMin(nextTime, time);
            haveNext = pDecoder->read(&next, &nextTime);
            const QMutexLocker lock(&m_mutex);
            if (m_quit) {
                return;
            }
        }
        if (show.isNull()) {
            continue;
        }
        const QImage preview = show.width() > kPreviewSize.width()
                ? show.scaled(kPreviewSize, Qt::KeepAspectRatio, Qt::SmoothTransformation)
                : show;
        {
            const QMutexLocker lock(&m_mutex);
            m_full = show;
            m_preview = preview;
        }
        emit newImage();
    }
}

VideoEngine* VideoEngine::s_pInstance = nullptr;

VideoEngine::Deck::Deck(const QString& deckGroup)
        : group(deckGroup),
          play(deckGroup, QStringLiteral("play")),
          position(deckGroup, QStringLiteral("playposition")),
          samples(deckGroup, QStringLiteral("track_samples")),
          sampleRate(deckGroup, QStringLiteral("track_samplerate")),
          volume(deckGroup, QStringLiteral("volume")),
          orientation(deckGroup, QStringLiteral("orientation")) {
}

VideoEngine::VideoEngine(UserSettingsPointer pConfig, QObject* pParent)
        : QObject(pParent),
          m_pConfig(pConfig),
          m_crossfader(QStringLiteral("[Master]"), QStringLiteral("crossfader")),
          m_pOutput(std::make_unique<ControlPushButton>(ConfigKey("[Candilix]", "video_output"))) {
    s_pInstance = this;
    m_pOutput->setButtonMode(ControlPushButton::TOGGLE);
    connect(m_pOutput.get(), &ControlPushButton::valueChanged, this, [this] {
        updateOutputWindow();
    });
    connect(&PlayerInfo::instance(), &PlayerInfo::trackChanged, this, &VideoEngine::slotTrackChanged);
    connect(qGuiApp, &QGuiApplication::screenAdded, this, &VideoEngine::slotScreensChanged);
    connect(qGuiApp,
            &QGuiApplication::screenRemoved,
            this,
            &VideoEngine::slotScreensChanged,
            Qt::QueuedConnection);
    connect(&m_timer, &QTimer::timeout, this, &VideoEngine::slotTick);
    m_timer.setTimerType(Qt::PreciseTimer);
    m_timer.start(kTickMillis);
}

VideoEngine::~VideoEngine() {
    m_timer.stop();
    m_pWindow.reset();
    s_pInstance = nullptr;
}

void VideoEngine::slotTrackChanged(const QString& group, TrackPointer pTrack) {
    for (const auto& pDeck : m_decks) {
        if (pDeck->group != group) {
            continue;
        }
        pDeck->pVideo.reset();
        pDeck->title.clear();
        pDeck->loaded = pTrack != nullptr;
        if (pTrack) {
            m_lastLoaded = group;
        }
        m_newImage = true;
        if (!pTrack) {
            return;
        }
        pDeck->title = pTrack->getInfo();
        pDeck->pVideo = std::make_unique<VideoThread>(pTrack->getLocation());
        connect(pDeck->pVideo.get(), &VideoThread::newImage, this, [this] {
            m_newImage = true;
        });
        pDeck->pVideo->start(QThread::LowPriority);
        return;
    }
}

void VideoEngine::slotTick() {
    // The decks are made after this object
    while (m_decks.size() < kNumDecks) {
        const QString group = QStringLiteral("[Channel%1]").arg(m_decks.size() + 1);
        if (!ControlObject::exists(ConfigKey(group, "playposition"))) {
            break;
        }
        m_decks.push_back(std::make_unique<Deck>(group));
        if (const auto pTrack = PlayerInfo::instance().getTrackInfo(group)) {
            slotTrackChanged(group, pTrack);
        }
    }

    const double crossfader = m_crossfader.get();
    bool playing = false;
    for (const auto& pDeck : m_decks) {
        playing = playing || (pDeck->loaded && pDeck->play.toBool());
    }
    for (const auto& pDeck : m_decks) {
        double weight = 0;
        if (!playing) {
            // Show what was loaded last, so that it can be cued
            weight = pDeck->loaded && pDeck->group == m_lastLoaded ? 1 : 0;
        } else if (pDeck->loaded && pDeck->play.toBool()) {
            const int side = static_cast<int>(pDeck->orientation.get()); // 0 left, 2 right
            const double fade = side == 0 ? 1 - crossfader : side == 2 ? 1 + crossfader : 1;
            weight = qBound(0.0, fade, 1.0) * qBound(0.0, pDeck->volume.get(), 1.0);
        }
        if (qAbs(weight - pDeck->weight) > 0.001) {
            pDeck->weight = weight;
            m_newImage = true;
        }
        if (!pDeck->pVideo) {
            continue;
        }
        const double rate = pDeck->sampleRate.get();
        if (rate <= 0) {
            continue;
        }
        const double seconds =
                qMax(0.0, pDeck->position.get()) * pDeck->samples.get() / 2 / rate;
        pDeck->pVideo->setTime(seconds);
    }
    if (std::exchange(m_newImage, false)) {
        emit updated();
    }
}

void VideoEngine::paint(QPainter* pPainter, const QRect& rect, bool preview) const {
    pPainter->fillRect(rect, Qt::black);
    pPainter->setRenderHint(QPainter::SmoothPixmapTransform);
    double total = 0;
    for (const auto& pDeck : m_decks) {
        if (pDeck->weight <= 0) {
            continue;
        }
        total += pDeck->weight;
        // Each deck covers the ones before it by its share of the volume
        pPainter->setOpacity(pDeck->weight / total);
        paintDeck(pPainter, rect, *pDeck, preview);
    }
    pPainter->setOpacity(1);
    if (total <= 0) {
        paintIdle(pPainter, rect, QString());
    }
}

void VideoEngine::paintDeck(
        QPainter* pPainter, const QRect& rect, const Deck& deck, bool preview) const {
    QImage image;
    if (deck.pVideo) {
        deck.pVideo->images(preview ? nullptr : &image, preview ? &image : nullptr);
    }
    if (image.isNull()) {
        paintIdle(pPainter, rect, deck.title);
        return;
    }
    const bool karaoke = deck.pVideo->isKaraoke();
    // Lyrics may already have been made to fit, so their own shape is used
    QSize shape = karaoke ? QSize(CdgDecoder::kVisibleWidth, CdgDecoder::kVisibleHeight)
                          : image.size();
    shape.scale(rect.size(), Qt::KeepAspectRatio);
    if (shape != rect.size()) {
        pPainter->fillRect(rect, karaoke ? QColor(image.pixel(0, 0)) : QColor(Qt::black));
    }
    QRect target(QPoint(0, 0), shape);
    target.moveCenter(rect.center());
    if (karaoke) {
        deck.pVideo->setLyricsSize(preview, shape * pPainter->device()->devicePixelRatioF());
    }
    pPainter->drawImage(target, image);
}

void VideoEngine::paintIdle(QPainter* pPainter, const QRect& rect, const QString& title) const {
    static const QIcon s_logo(QStringLiteral(MIXXX_ICON_PATH));
    pPainter->fillRect(rect, kBackground);
    const int size = qMin(rect.width(), rect.height()) / 4;
    if (size < 8) {
        return;
    }
    QRect logo(0, 0, size, size);
    logo.moveCenter(rect.center() - QPoint(0, size / 3));
    s_logo.paint(pPainter, logo);
    QFont font = QApplication::font();
    font.setPixelSize(qMax(9, size / 5));
    font.setBold(true);
    pPainter->setFont(font);
    pPainter->setPen(kOrange);
    const QString text = title.isEmpty() ? QStringLiteral("GENRES BOW TO NO ONE") : title;
    const QRect line(rect.left() + size / 4,
            logo.bottom() + size / 5,
            rect.width() - size / 2,
            size / 3);
    pPainter->drawText(line,
            Qt::AlignCenter,
            QFontMetrics(font).elidedText(text, Qt::ElideRight, line.width()));
}

QScreen* VideoEngine::outputScreen() const {
    const auto screens = QGuiApplication::screens();
    const QString chosen = m_pConfig->getValueString(kScreenKey);
    const QWidget* pMain = nullptr;
    const auto windows = QApplication::topLevelWidgets();
    for (const QWidget* pWidget : windows) {
        if (pWidget->inherits("MixxxMainWindow")) {
            pMain = pWidget;
        }
    }
    const QScreen* pMainScreen = pMain ? pMain->screen() : QGuiApplication::primaryScreen();
    for (QScreen* pScreen : screens) {
        // Never cover the decks, even if the displays were swapped round
        if (pScreen->name() == chosen && pScreen != pMainScreen) {
            return pScreen;
        }
    }
    for (QScreen* pScreen : screens) {
        if (pScreen != pMainScreen) {
            return pScreen;
        }
    }
    return nullptr;
}

void VideoEngine::chooseScreen(QScreen* pScreen) {
    m_pConfig->setValue(kScreenKey, pScreen->name());
    setOutputEnabled(true);
    updateOutputWindow();
}

bool VideoEngine::outputEnabled() const {
    return m_pOutput->toBool();
}

void VideoEngine::setOutputEnabled(bool enabled) {
    if (enabled != outputEnabled()) {
        m_pOutput->setAndConfirm(enabled ? 1.0 : 0.0);
        updateOutputWindow();
    }
}

void VideoEngine::slotScreensChanged() {
    if (outputEnabled() && !outputScreen()) {
        // The second display was unplugged. The picture must not land on top of
        // the decks; it comes back by itself together with the display.
        if (m_pWindow) {
            m_pWindow->hide();
        }
        emit outputChanged();
        return;
    }
    updateOutputWindow();
}

void VideoEngine::updateOutputWindow() {
    if (outputEnabled()) {
        if (!m_pWindow) {
            m_pWindow = std::make_unique<VideoOutputWindow>(this);
        }
        m_pWindow->showOn(outputScreen());
    } else if (m_pWindow) {
        m_pWindow->hide();
        for (const auto& pDeck : m_decks) {
            if (pDeck->pVideo) {
                pDeck->pVideo->setLyricsSize(false, QSize());
            }
        }
    }
    emit outputChanged();
}

void VideoEngine::extendDesktop() {
#ifdef __WINDOWS__
    // The same as pressing Windows+P and choosing Extend
    QProcess::startDetached(QStringLiteral("DisplaySwitch.exe"), {QStringLiteral("/extend")});
#endif
}

} // namespace candilix
