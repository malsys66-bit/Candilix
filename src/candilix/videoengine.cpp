#include "candilix/videoengine.h"

#include <QApplication>
#include <QElapsedTimer>
#include <QFontMetrics>
#include <QIcon>
#include <QLinearGradient>
#include <QPainter>
#include <QProcess>
#include <QRandomGenerator>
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
#include "waveform/waveform.h"

namespace candilix {

namespace {
const mixxx::Logger kLogger("Video");
constexpr int kNumDecks = 4;
constexpr int kTickMillis = 16;
// Lyrics change up to 300 times a second. Nobody can see that.
constexpr int kLyricsMillis = 40;
constexpr QSize kPreviewSize(800, 450);
const ConfigKey kScreenKey("[Candilix]", "video_screen");
const ConfigKey kTransitionKey("[Candilix]", "video_transition");
const ConfigKey kKaleidoscopeKey("[Candilix]", "kaleidoscope");
constexpr int kKaleidoscopeMillis = 33;
constexpr int kKaleidoscopeSize = 600;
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
        return;
    }
    runKaleidoscope();
}

void VideoThread::setKaleidoscope(bool enabled) {
    const QMutexLocker lock(&m_mutex);
    if (m_kaleidoscope != enabled) {
        m_kaleidoscope = enabled;
        m_timeChanged = true;
        m_changed.wakeAll();
    }
}

void VideoThread::setLevels(const MusicLevels& levels) {
    const QMutexLocker lock(&m_mutex);
    m_levels = levels;
}

void VideoThread::runKaleidoscope() {
    std::unique_ptr<Kaleidoscope> pKaleidoscope;
    QElapsedTimer sinceImage;
    while (true) {
        MusicLevels levels;
        {
            QMutexLocker lock(&m_mutex);
            // The time stands still while the song is paused, and so does this
            while (!m_quit && (!m_timeChanged || (!m_kaleidoscope && !m_isKaleidoscope))) {
                m_changed.wait(&m_mutex);
            }
            while (!m_quit && sinceImage.isValid() && m_kaleidoscope &&
                    sinceImage.elapsed() < kKaleidoscopeMillis) {
                m_changed.wait(&m_mutex,
                        static_cast<unsigned long>(
                                qMax<qint64>(1, kKaleidoscopeMillis - sinceImage.elapsed())));
            }
            if (m_quit) {
                return;
            }
            m_timeChanged = false;
            levels = m_levels;
            if (!m_kaleidoscope) {
                m_isKaleidoscope = false;
                m_full = QImage();
                m_preview = QImage();
            }
        }
        if (!m_isKaleidoscope && pKaleidoscope) {
            pKaleidoscope.reset();
            sinceImage.invalidate();
            emit newImage();
            continue;
        }
        if (!pKaleidoscope) {
            pKaleidoscope = std::make_unique<Kaleidoscope>(static_cast<uint32_t>(qHash(m_path)));
        }
        const double seconds = sinceImage.isValid() ? sinceImage.elapsed() / 1000.0 : 0;
        sinceImage.start();
        const QImage image = pKaleidoscope->draw(kKaleidoscopeSize, seconds, levels);
        {
            const QMutexLocker lock(&m_mutex);
            m_full = image;
            m_preview = image;
        }
        m_isKaleidoscope = true;
        emit newImage();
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
    m_transition = static_cast<VideoTransition>(m_pConfig->getValue(kTransitionKey, 0));
    m_kaleidoscope = m_pConfig->getValue(kKaleidoscopeKey, true);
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
        pDeck->artist.clear();
        pDeck->pTrack = pTrack;
        pDeck->loaded = pTrack != nullptr;
        if (pTrack) {
            m_lastLoaded = group;
        }
        m_newImage = true;
        if (!pTrack) {
            return;
        }
        pDeck->title = pTrack->getTitle();
        pDeck->artist = pTrack->getArtist();
        if (pDeck->title.isEmpty()) {
            pDeck->title = pTrack->getInfo();
        }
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
        const bool kaleidoscope = m_kaleidoscope && m_pWindow && m_pWindow->isVisible() &&
                pDeck->weight > 0;
        pDeck->pVideo->setKaleidoscope(kaleidoscope);
        if (kaleidoscope && pDeck->pVideo->isKaleidoscope()) {
            MusicLevels levels;
            const auto pWaveform = pDeck->pTrack ? pDeck->pTrack->getWaveform() : nullptr;
            const int size = pWaveform ? pWaveform->getDataSize() : 0;
            // Two values, for left and right, belong together
            const int at = static_cast<int>(pDeck->position.get() * size / 2) * 2;
            if (at >= 0 && at + 1 < size && at < pWaveform->getCompletion()) {
                levels.low = static_cast<float>(pWaveform->getLow(at)) / 255;
                levels.mid = static_cast<float>(pWaveform->getMid(at)) / 255;
                levels.high = static_cast<float>(pWaveform->getHigh(at)) / 255;
            }
            pDeck->pVideo->setLevels(levels);
        }
        const double seconds =
                qMax(0.0, pDeck->position.get()) * pDeck->samples.get() / 2 / rate;
        pDeck->pVideo->setTime(seconds);
    }
    int visible = 0;
    for (const auto& pDeck : m_decks) {
        visible += pDeck->weight > 0 ? 1 : 0;
    }
    if (visible > 1 && !m_mixing) {
        // Another one than last time
        const int last = static_cast<int>(VideoTransition::Last);
        const int next = static_cast<int>(m_randomTransition) + 1 +
                QRandomGenerator::global()->bounded(last);
        m_randomTransition = static_cast<VideoTransition>(next % (last + 1));
    }
    m_mixing = visible > 1;
    if (std::exchange(m_newImage, false)) {
        emit updated();
    }
}

void VideoEngine::paint(QPainter* pPainter, const QRect& rect, bool preview) const {
    pPainter->fillRect(rect, Qt::black);
    pPainter->setRenderHint(QPainter::SmoothPixmapTransform);
    std::vector<const Deck*> visible;
    double total = 0;
    for (const auto& pDeck : m_decks) {
        if (pDeck->weight > 0) {
            visible.push_back(pDeck.get());
        }
    }
    if (visible.empty()) {
        paintIdle(pPainter, rect, QString());
        return;
    }
    const auto draw = [this, preview](const Deck* pDeck) {
        return [this, preview, pDeck](QPainter* pTarget, const QRect& target) {
            paintDeck(pTarget, target, *pDeck, preview);
        };
    };
    if (visible.size() == 2) {
        drawTransition(pPainter,
                rect,
                m_transition == VideoTransition::Random ? m_randomTransition : m_transition,
                visible[1]->weight / (visible[0]->weight + visible[1]->weight),
                draw(visible[0]),
                draw(visible[1]));
        return;
    }
    for (const Deck* pDeck : visible) {
        total += pDeck->weight;
        // Each deck covers the ones before it by its share of the volume
        pPainter->setOpacity(pDeck->weight / total);
        paintDeck(pPainter, rect, *pDeck, preview);
    }
    pPainter->setOpacity(1);
}

void VideoEngine::paintDeck(
        QPainter* pPainter, const QRect& rect, const Deck& deck, bool preview) const {
    QImage image;
    if (deck.pVideo) {
        deck.pVideo->images(preview ? nullptr : &image, preview ? &image : nullptr);
    }
    if (image.isNull()) {
        paintIdle(pPainter,
                rect,
                deck.artist.isEmpty() ? deck.title
                                      : deck.artist + QStringLiteral(" - ") + deck.title);
        return;
    }
    if (deck.pVideo->isKaleidoscope()) {
        paintKaleidoscope(pPainter, rect, deck, image);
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

void VideoEngine::paintKaleidoscope(
        QPainter* pPainter, const QRect& rect, const Deck& deck, const QImage& image) const {
    const int height = rect.height();
    QLinearGradient background(rect.topLeft(), rect.bottomLeft());
    background.setColorAt(0, QColor(0x0B, 0x0B, 0x12));
    background.setColorAt(1, QColor(0x1C, 0x16, 0x2A));
    pPainter->fillRect(rect, background);

    // The title is directly below the kaleidoscope, with the artist under it
    const int titleSize = qMax(9, qMin(height / 13, rect.width() / 18));
    const int artistSize = titleSize * 6 / 10;
    const int text = titleSize * 14 / 10 + (deck.artist.isEmpty() ? 0 : artistSize * 15 / 10);
    const int margin = height / 30;
    const int size = qMin(rect.width() - 2 * margin, height - text - 3 * margin);
    if (size < 16) {
        return;
    }
    const int top = rect.top() + (height - size - margin / 2 - text) / 2;
    const QRect round(rect.center().x() - size / 2, top, size, size);
    pPainter->drawImage(round, image);

    QFont font = QApplication::font();
    font.setBold(true);
    font.setPixelSize(titleSize);
    pPainter->setFont(font);
    QRect line(rect.left() + margin,
            round.bottom() + margin / 2,
            rect.width() - 2 * margin,
            titleSize * 14 / 10);
    pPainter->setPen(kOrange);
    pPainter->drawText(line,
            Qt::AlignCenter,
            QFontMetrics(font).elidedText(deck.title, Qt::ElideRight, line.width()));
    if (!deck.artist.isEmpty()) {
        font.setBold(false);
        font.setPixelSize(artistSize);
        pPainter->setFont(font);
        line = QRect(line.left(), line.bottom(), line.width(), artistSize * 15 / 10);
        pPainter->setPen(QColor(0xE8, 0xE4, 0xDC));
        pPainter->drawText(line,
                Qt::AlignCenter,
                QFontMetrics(font).elidedText(deck.artist, Qt::ElideRight, line.width()));
    }
}

VideoTransition VideoEngine::transition() const {
    return m_transition;
}

void VideoEngine::setTransition(VideoTransition transition) {
    m_transition = transition;
    m_pConfig->setValue(kTransitionKey, static_cast<int>(transition));
    m_newImage = true;
}

bool VideoEngine::kaleidoscopeEnabled() const {
    return m_kaleidoscope;
}

void VideoEngine::setKaleidoscopeEnabled(bool enabled) {
    m_kaleidoscope = enabled;
    m_pConfig->setValue(kKaleidoscopeKey, enabled);
    m_newImage = true;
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
