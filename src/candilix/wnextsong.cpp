#include "candilix/wnextsong.h"

#include <QComboBox>
#include <QDir>
#include <QDrag>
#include <QFileDialog>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QPushButton>
#include <QSqlQuery>
#include <QThread>
#include <QUrl>
#include <QVBoxLayout>
#include <QtConcurrentRun>
#include <algorithm>
#include <cmath>
#include <vector>

#include "analyzer/analyzerscheduledtrack.h"
#include "candilix/decks.h"
#include "candilix/karaokefiles.h"
#include "candilix/nextsong.h"
#include "candilix/songkind.h"
#include "control/controlobject.h"
#include "library/dao/playlistdao.h"
#include "library/dao/trackdao.h"
#include "library/library.h"
#include "library/queryutil.h"
#include "library/trackcollection.h"
#include "library/trackcollectionmanager.h"
#include "mixer/playerinfo.h"
#include "mixer/playermanager.h"
#include "moc_wnextsong.cpp"
#include "track/globaltrackcache.h"
#include "track/keyutils.h"
#include "track/track.h"
#include "util/db/dbconnectionpooled.h"
#include "util/db/dbconnectionpooler.h"
#include "util/fileinfo.h"

using candilix::KeyMatch;
using candilix::NextSongMatch;

namespace {

const ConfigKey kSourceKey("[Candilix]", "next_song_from");
const ConfigKey kMeasureKey("[Candilix]", "measure_songs");
const ConfigKey kExplorerPathKey("[Candilix]", "explorer_path");
// Shorter files are samples and loops, longer ones are whole mixes
constexpr int kMinSeconds = 60;
constexpr int kMaxSeconds = 20 * 60;
constexpr int kStartMillis = 15000;
constexpr int kAllPlaylists = -1;
constexpr int kWholeLibrary = -2;
constexpr int kRows = 5; // that can be seen without scrolling
constexpr int kMaxSuggestions = 25;
enum Column { kMatch, kSong, kBpm, kKey, kReason, kNumColumns };

struct Candidate {
    const NextSongInfo* pSong;
    double bpm;
    mixxx::track::io::key::ChromaticKey key;
    NextSongMatch match;
};

/// Runs in the background, because a big library takes a while to read
NextSongInfos readSongs(const mixxx::DbConnectionPoolPtr& pPool, const QString& sql) {
    auto pSongs = std::make_shared<std::vector<NextSongInfo>>();
    const mixxx::DbConnectionPooler pooler(pPool);
    const QSqlDatabase database = mixxx::DbConnectionPooled(pPool);
    QSqlQuery query(database);
    query.setForwardOnly(true);
    if (!query.exec(sql)) {
        LOG_FAILED_QUERY(query);
        return nullptr;
    }
    while (query.next()) {
        const QString artist = query.value(1).toString();
        const QString title = query.value(2).toString();
        pSongs->push_back({TrackId(query.value(0)),
                query.value(6).toString(),
                artist.isEmpty() ? title : artist + QStringLiteral(" - ") + title,
                query.value(3).toDouble(),
                KeyUtils::keyFromNumericValue(query.value(4).toInt()),
                query.value(5).toBool()});
    }
    return pSongs;
}

QString keyText(mixxx::track::io::key::ChromaticKey key) {
    if (key == mixxx::track::io::key::INVALID) {
        return QStringLiteral("?");
    }
    // The number on the wheel makes it easy to see why two keys match
    return QStringLiteral("%1 (%2)").arg(
            KeyUtils::keyToString(key, KeyUtils::KeyNotation::Traditional),
            KeyUtils::keyToString(key, KeyUtils::KeyNotation::Lancelot));
}

QString matchText(double score) {
    return score >= 0.85 ? QObject::tr("Great")
            : score >= 0.65 ? QObject::tr("Good")
            : score >= 0.45 ? QObject::tr("Fair")
                            : QObject::tr("Poor");
}

QString reasonText(const NextSongMatch& match) {
    QString key;
    switch (match.key) {
    case KeyMatch::Same:
        key = QObject::tr("same key");
        break;
    case KeyMatch::Relative:
        key = QObject::tr("matching key, minor/major swap");
        break;
    case KeyMatch::Neighbour:
        key = QObject::tr("matching key");
        break;
    case KeyMatch::EnergyBoost:
        key = QObject::tr("lifts the energy");
        break;
    case KeyMatch::Clash:
        key = QObject::tr("keys clash");
        break;
    case KeyMatch::Unknown:
        key = QObject::tr("key not known");
        break;
    }
    QString tempo = std::abs(match.tempoChange) < 0.05
            ? QObject::tr("same speed")
            : QObject::tr("%1% speed").arg(
                      (match.tempoChange > 0 ? QStringLiteral("+") : QString()) +
                      QString::number(match.tempoChange, 'f', 1));
    if (match.tempoFactor > 1) {
        tempo += QObject::tr(" at half time");
    } else if (match.tempoFactor < 1) {
        tempo += QObject::tr(" at double time");
    }
    return key + QStringLiteral(", ") + tempo;
}

} // namespace

void NextSongList::startDrag(Qt::DropActions) {
    const auto* pItem = currentItem();
    if (!pItem) {
        return;
    }
    auto* pMimeData = new QMimeData();
    pMimeData->setUrls({QUrl::fromLocalFile(pItem->data(0, kPathRole).toString())});
    auto* pDrag = new QDrag(this);
    pDrag->setMimeData(pMimeData);
    pDrag->setPixmap(QPixmap(QStringLiteral(":/images/library/ic_library_drag_and_drop.svg")));
    pDrag->exec(Qt::CopyAction);
}

WNextSong::WNextSong(QWidget* pParent,
        UserSettingsPointer pConfig,
        Library* pLibrary,
        PlayerManager* pPlayerManager)
        : QWidget(pParent),
          WBaseWidget(this),
          m_pConfig(pConfig),
          m_pLibrary(pLibrary),
          m_pPlayerManager(pPlayerManager),
          m_pPlaying(new QLabel(this)),
          m_pSource(new QComboBox(this)),
          m_pMeasure(new QPushButton(this)),
          m_pScan(new QPushButton(tr("SCAN"), this)),
          m_pList(new NextSongList(this)),
          m_pScheduler(TrackAnalysisScheduler::NullPointer()),
          m_triedFile(QDir(pConfig->getSettingsPath()).filePath(QStringLiteral("measured.txt"))) {
    auto* pLayout = new QVBoxLayout(this);
    pLayout->setContentsMargins(0, 0, 0, 0);
    pLayout->setSpacing(2);
    auto* pBar = new QHBoxLayout();
    pBar->setSpacing(6);
    auto* pTitle = new QLabel(tr("NEXT SONG"), this);
    pTitle->setObjectName(QStringLiteral("NextSongTitle"));
    m_pPlaying->setObjectName(QStringLiteral("NextSongPlaying"));
    m_pPlaying->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_pSource->setFocusPolicy(Qt::NoFocus);
    m_pSource->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    m_pSource->setMaximumWidth(220);
    m_pSource->setToolTip(tr("Where the suggestions come from"));
    m_pMeasure->setFocusPolicy(Qt::NoFocus);
    m_pMeasure->setToolTip(tr("Tempo and key of all songs are measured while no music plays.\n"
                              "Click to stop or go on."));
    m_pMeasure->hide();
    m_pScan->setFocusPolicy(Qt::NoFocus);
    m_pScan->setToolTip(tr("Add folders and drives with songs and videos to the suggestions"));
    auto* pScanMenu = new QMenu(m_pScan);
    m_pScan->setMenu(pScanMenu);
    connect(pScanMenu, &QMenu::aboutToShow, this, &WNextSong::slotFillScanMenu);
    pBar->addWidget(pTitle);
    pBar->addWidget(m_pPlaying, 1);
    pBar->addWidget(m_pMeasure);
    pBar->addWidget(m_pScan);
    pBar->addWidget(m_pSource);
    pLayout->addLayout(pBar);

    m_pList->setObjectName(QStringLiteral("NextSongList"));
    m_pList->setColumnCount(kNumColumns);
    m_pList->setHeaderLabels({tr("Match"), tr("Song"), tr("BPM"), tr("Key"), tr("Why")});
    m_pList->setRootIsDecorated(false);
    m_pList->setUniformRowHeights(true);
    m_pList->setDragEnabled(true);
    m_pList->setDragDropMode(QAbstractItemView::DragOnly);
    m_pList->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_pList->setContextMenuPolicy(Qt::CustomContextMenu);
    m_pList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto* pHeader = m_pList->header();
    pHeader->setStretchLastSection(false);
    pHeader->setSectionResizeMode(QHeaderView::ResizeToContents);
    pHeader->setSectionResizeMode(kSong, QHeaderView::Stretch);
    pLayout->addWidget(m_pList);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    connect(m_pList, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem* pItem) {
        load(pItem, 0);
    });
    connect(m_pList, &QWidget::customContextMenuRequested, this, &WNextSong::slotContextMenu);
    connect(m_pMeasure, &QPushButton::clicked, this, &WNextSong::slotMeasureClicked);
    connect(m_pSource, qOverload<int>(&QComboBox::activated), this, [this] {
        m_pConfig->setValue(kSourceKey, m_pSource->currentData().toInt());
        refresh();
    });

    // Many changes can arrive at once, for example while songs are analyzed
    m_refreshTimer.setSingleShot(true);
    m_refreshTimer.setInterval(700);
    connect(&m_refreshTimer, &QTimer::timeout, this, &WNextSong::refresh);
    const auto refreshSoon = [this] {
        if (!m_refreshTimer.isActive()) {
            m_refreshTimer.start(m_pScheduler ? 4000 : 700);
        }
    };
    auto* pCollection = m_pLibrary->trackCollectionManager()->internalCollection();
    const auto* pPlaylists = &pCollection->getPlaylistDAO();
    connect(pPlaylists, &PlaylistDAO::added, this, &WNextSong::slotFillSources);
    connect(pPlaylists, &PlaylistDAO::deleted, this, &WNextSong::slotFillSources);
    connect(pPlaylists, &PlaylistDAO::renamed, this, &WNextSong::slotFillSources);
    connect(pPlaylists, &PlaylistDAO::playlistContentChanged, this, refreshSoon);
    connect(pCollection, &TrackCollection::tracksChanged, this, refreshSoon);
    connect(pCollection, &TrackCollection::tracksAdded, this, refreshSoon);
    connect(&PlayerInfo::instance(), &PlayerInfo::trackChanged, this, refreshSoon);

    connect(&m_reader, &QFutureWatcher<NextSongInfos>::finished, this, &WNextSong::slotSongsRead);

    if (m_triedFile.open(QIODevice::ReadWrite)) {
        const auto lines = m_triedFile.readAll().split('\n');
        for (const QByteArray& line : lines) {
            m_tried.insert(line.toInt());
        }
    }
    m_measureTimer.setSingleShot(true);
    connect(&m_measureTimer, &QTimer::timeout, this, &WNextSong::measure);
    const auto* pManager = m_pLibrary->trackCollectionManager();
    connect(pManager, &TrackCollectionManager::libraryScanStarted, this, [this] {
        m_scanning = true;
        refresh();
    });
    connect(pManager, &TrackCollectionManager::libraryScanFinished, this, [this] {
        m_scanning = false;
        // Start again, because new songs come first
        m_pScheduler.reset();
        refresh();
        m_measureTimer.start(1000);
    });
    // Let the program start in peace
    m_measureTimer.start(kStartMillis);

    connect(candilix::SongKinds::instance(), &candilix::SongKinds::changed, this, refreshSoon);
    slotFillSources();
    connect(&m_deckTimer, &QTimer::timeout, this, &WNextSong::slotCheckDeck);
    m_deckTimer.start(500);
}

WNextSong::~WNextSong() = default;

void WNextSong::measure() {
    if (m_pScheduler || m_scanning || !m_pConfig->getValue(kMeasureKey, true)) {
        updateMeasureButton();
        return;
    }
    // Songs in playlists first, then the newest
    QSqlQuery query(m_pLibrary->trackCollectionManager()->internalCollection()->database());
    query.setForwardOnly(true);
    if (!query.exec(QStringLiteral(
                "SELECT library.id FROM library "
                "INNER JOIN track_locations ON library.location = track_locations.id "
                "WHERE mixxx_deleted = 0 AND fs_deleted = 0 "
                "AND duration BETWEEN %1 AND %2 "
                "AND (bpm IS NULL OR bpm <= 0 OR key_id IS NULL OR key_id = 0) "
                "ORDER BY library.id NOT IN (SELECT track_id FROM PlaylistTracks), "
                "datetime_added DESC, library.id DESC")
                            .arg(kMinSeconds)
                            .arg(kMaxSeconds))) {
        LOG_FAILED_QUERY(query);
        return;
    }
    QList<AnalyzerScheduledTrack> tracks;
    while (query.next()) {
        if (!m_tried.contains(query.value(0).toInt())) {
            tracks.append(AnalyzerScheduledTrack(TrackId(query.value(0))));
        }
    }
    m_toMeasure = static_cast<int>(tracks.size());
    m_numMeasured = 0;
    if (!tracks.isEmpty()) {
        // Half of the processor at most. It never runs while music plays.
        m_pScheduler = m_pLibrary->createTrackAnalysisScheduler(
                qBound(1, QThread::idealThreadCount() / 2, 6),
                static_cast<AnalyzerModeFlags>(
                        AnalyzerModeFlags::WithBeats | AnalyzerModeFlags::LowPriority));
        connect(m_pScheduler.get(),
                &TrackAnalysisScheduler::trackProgress,
                this,
                [this](TrackId id, AnalyzerProgress progress) {
                    if (progress == kAnalyzerProgressDone || progress == kAnalyzerProgressUnknown) {
                        measured(id);
                    }
                });
        connect(m_pScheduler.get(),
                &TrackAnalysisScheduler::finished,
                this,
                [this] {
                    m_pScheduler.reset();
                    refresh();
                    // Songs that were added meanwhile
                    m_measureTimer.start(5000);
                },
                Qt::QueuedConnection);
        m_pScheduler->scheduleTracks(tracks);
        if (!m_waiting) {
            m_pScheduler->resume();
        }
    }
    updateMeasureButton();
}

void WNextSong::setWaiting(bool wait) {
    if (wait == m_waiting) {
        return;
    }
    m_waiting = wait;
    if (m_pScheduler) {
        if (wait) {
            m_pScheduler->suspend();
        } else {
            m_pScheduler->resume();
        }
    }
    updateMeasureButton();
}

void WNextSong::measured(TrackId id) {
    ++m_numMeasured;
    m_fresh.insert(id);
    const int number = id.toVariant().toInt();
    if (!m_tried.contains(number)) {
        m_tried.insert(number);
        m_triedFile.write(QByteArray::number(number) + '\n');
        m_triedFile.flush();
    }
    updateMeasureButton();
    if (!m_refreshTimer.isActive()) {
        m_refreshTimer.start(4000);
    }
}

void WNextSong::updateMeasureButton() {
    const bool on = m_pConfig->getValue(kMeasureKey, true);
    m_pMeasure->setVisible(!on || m_pScheduler);
    if (on && m_waiting && m_pScheduler) {
        m_pMeasure->setText(tr("%1 to measure when the music stops")
                                    .arg(qMax(1, m_toMeasure - m_numMeasured)));
        return;
    }
    m_pMeasure->setText(on ? tr("Measuring %1 of %2")
                                     .arg(qMin(m_numMeasured + 1, m_toMeasure))
                                     .arg(m_toMeasure)
                           : tr("Measuring is off"));
}

void WNextSong::slotMeasureClicked() {
    const bool on = !m_pConfig->getValue(kMeasureKey, true);
    m_pConfig->setValue(kMeasureKey, on);
    if (on) {
        measure();
    } else {
        m_pScheduler.reset();
        updateMeasureButton();
    }
}

void WNextSong::slotFillScanMenu() {
    QMenu* pMenu = m_pScan->menu();
    pMenu->clear();
    const QString open = m_pConfig->getValueString(kExplorerPathKey);
    if (!open.isEmpty()) {
        pMenu->addAction(tr("Add the open folder: %1")
                                 .arg(QDir::toNativeSeparators(open).replace('&', QStringLiteral("&&"))),
                this,
                [this, open] { addFolder(open); });
    }
    pMenu->addAction(tr("Add another folder or drive..."), this, [this] {
        const QString path = QFileDialog::getExistingDirectory(
                window(), tr("Choose a folder or drive with songs and videos"));
        if (!path.isEmpty()) {
            addFolder(path);
        }
    });
    pMenu->addSeparator();
    pMenu->addAction(tr("Look for new songs in all added folders"), this, [this] {
        m_pLibrary->trackCollectionManager()->startLibraryScan();
    });
    pMenu->actions().constLast()->setEnabled(!m_scanning);
}

void WNextSong::addFolder(const QString& path) {
    auto* pManager = m_pLibrary->trackCollectionManager();
    switch (pManager->addDirectory(mixxx::FileInfo(path))) {
    case DirectoryDAO::AddResult::Ok:
    case DirectoryDAO::AddResult::AlreadyWatching:
        pManager->startLibraryScan();
        return;
    default:
        QMessageBox::information(window(),
                tr("Scan"),
                tr("This folder can't be read:\n%1").arg(QDir::toNativeSeparators(path)));
    }
}

void WNextSong::installKeyboardFilter(QObject* pFilter) {
    m_pList->installEventFilter(pFilter);
}

void WNextSong::slotFillSources() {
    const int selected = m_pConfig->getValue(kSourceKey, kWholeLibrary);
    m_pSource->clear();
    m_pSource->addItem(tr("All songs and videos"), kWholeLibrary);
    m_pSource->addItem(tr("All playlists"), kAllPlaylists);
    const auto& playlists =
            m_pLibrary->trackCollectionManager()->internalCollection()->getPlaylistDAO();
    const auto automix = playlists.getPlaylists(PlaylistDAO::PLHT_AUTO_DJ);
    for (const auto& [id, name] : automix) {
        m_pSource->addItem(tr("Automix"), id);
    }
    const auto own = playlists.getPlaylists(PlaylistDAO::PLHT_NOT_HIDDEN);
    for (const auto& [id, name] : own) {
        m_pSource->addItem(name, id);
    }
    m_pSource->setCurrentIndex(qMax(0, m_pSource->findData(selected)));
    m_refreshTimer.start();
}

void WNextSong::slotCheckDeck() {
    auto& players = PlayerInfo::instance();
    const int deck = players.getCurrentPlayingDeck();
    TrackPointer pTrack;
    double bpm = 0;
    int key = 0;
    // Measuring goes on when no music was heard for ten seconds
    m_quietTicks = deck >= 0 ? 0 : m_quietTicks + 1;
    setWaiting(m_quietTicks < 20);
    if (deck >= 0) {
        const QString group = PlayerManager::groupForDeck(deck);
        pTrack = players.getTrackInfo(group);
        // The tempo and key that are heard, including the pitch fader
        bpm = ControlObject::get(ConfigKey(group, QStringLiteral("bpm")));
        key = static_cast<int>(ControlObject::get(ConfigKey(group, QStringLiteral("key"))));
    }
    if (pTrack && pTrack->getId().isValid()) {
        m_played.insert(pTrack->getId());
    }
    if (pTrack == m_pPlayingTrack && std::abs(bpm - m_bpm) < 0.1 && key == m_key) {
        return;
    }
    // Keep the last suggestions while the decks are stopped for a moment
    if (!pTrack && m_pPlayingTrack) {
        return;
    }
    m_pPlayingTrack = pTrack;
    m_bpm = bpm;
    m_key = key;
    showSuggestions();
}

void WNextSong::refresh() {
    m_refreshTimer.stop();
    if (m_reader.isRunning()) {
        m_readAgain = true;
        return;
    }
    const int source = m_pSource->currentData().toInt();
    QString sql = QStringLiteral(
            "SELECT DISTINCT library.id, artist, title, bpm, key_id, played, "
            "track_locations.location FROM library "
            "INNER JOIN track_locations ON library.location = track_locations.id ");
    if (source != kWholeLibrary) {
        sql += QStringLiteral(
                "INNER JOIN PlaylistTracks ON PlaylistTracks.track_id = library.id "
                "INNER JOIN Playlists ON Playlists.id = PlaylistTracks.playlist_id ");
    }
    sql += QStringLiteral("WHERE mixxx_deleted = 0 AND fs_deleted = 0 ");
    if (source == kAllPlaylists) {
        sql += QStringLiteral("AND Playlists.hidden IN (%1, %2)")
                       .arg(static_cast<int>(PlaylistDAO::PLHT_NOT_HIDDEN))
                       .arg(static_cast<int>(PlaylistDAO::PLHT_AUTO_DJ));
    } else if (source == kWholeLibrary) {
        sql += QStringLiteral("AND duration BETWEEN %1 AND %2").arg(kMinSeconds).arg(kMaxSeconds);
    } else {
        sql += QStringLiteral("AND Playlists.id = %1").arg(source);
    }
    m_reader.setFuture(QtConcurrent::run(readSongs, m_pLibrary->dbConnectionPool(), sql));
}

void WNextSong::slotSongsRead() {
    if (const NextSongInfos pSongs = m_reader.result()) {
        m_pSongs = pSongs;
        for (const NextSongInfo& song : *m_pSongs) {
            if (song.bpm > 0) {
                m_fresh.remove(song.id);
            }
        }
    }
    showSuggestions();
    if (m_readAgain) {
        m_readAgain = false;
        m_refreshTimer.start(700);
    }
}

void WNextSong::showSuggestions() {
    if (!m_pSongs) {
        return;
    }
    const TrackId selected = m_pList->currentItem()
            ? TrackId(m_pList->currentItem()->data(0, NextSongList::kIdRole))
            : TrackId();
    m_pList->clear();

    QSet<TrackId> loaded;
    const auto loadedTracks = PlayerInfo::instance().getLoadedTracks();
    for (auto it = loadedTracks.constBegin(); it != loadedTracks.constEnd(); ++it) {
        if (it.value() && PlayerManager::isDeckGroup(it.key())) {
            loaded.insert(it.value()->getId());
        }
    }
    const auto playingKey = KeyUtils::keyFromNumericValue(m_key);
    const QString playingName = m_pPlayingTrack ? m_pPlayingTrack->getInfo() : QString();
    std::vector<Candidate> candidates;
    const int numSongs = static_cast<int>(m_pSongs->size());
    int numReady = 0;
    for (const NextSongInfo& song : *m_pSongs) {
        Candidate candidate{&song, song.bpm, song.key, {}};
        if (m_fresh.contains(song.id)) {
            // Fresh results stay in memory until the song is no longer in use
            if (const auto pTrack = GlobalTrackCacheLocker().lookupTrackById(song.id)) {
                candidate.bpm = pTrack->getBpm();
                candidate.key = pTrack->getKey();
            }
        }
        if (candidate.bpm <= 0) {
            continue;
        }
        ++numReady;
        if (song.played || m_played.contains(song.id) || loaded.contains(song.id) ||
                song.name == playingName) {
            continue;
        }
        candidate.match = candilix::matchNextSong(
                m_bpm, playingKey, candidate.bpm, candidate.key);
        candidates.push_back(candidate);
    }

    // Exactly as high as the rows, so that the track list keeps its space
    m_pList->setFixedHeight(m_pList->header()->sizeHint().height() +
            (m_pList->fontMetrics().height() + 4) * kRows + 4);
    QString status;
    if (m_scanning) {
        status = tr("Looking for songs and videos...");
    } else if (!m_pPlayingTrack) {
        status = tr("Play a song to see what goes with it. Ready: %1 of %2").arg(numReady).arg(numSongs);
    } else if (m_bpm <= 0) {
        status = tr("Waiting for the tempo of the playing song");
    } else {
        status = tr("to follow %1 BPM, %2").arg(QString::number(m_bpm, 'f', 1), keyText(playingKey));
        if (numSongs == 0) {
            status += tr(": this list is empty");
        } else if (candidates.empty()) {
            status += tr(": no unplayed songs left here");
        } else {
            status += tr(", from %1 of %2 songs").arg(numReady).arg(numSongs);
        }
    }
    m_pPlaying->setText(status);
    if (!m_pPlayingTrack || m_bpm <= 0) {
        return;
    }

    std::stable_sort(candidates.begin(), candidates.end(), [](const auto& a, const auto& b) {
        if (a.match.score != b.match.score) {
            return a.match.score > b.match.score;
        }
        return std::abs(a.match.tempoChange) < std::abs(b.match.tempoChange);
    });
    QSet<QString> shown;
    for (const Candidate& candidate : candidates) {
        const NextSongInfo& song = *candidate.pSong;
        if (shown.size() >= kMaxSuggestions || candidate.match.score <= 0) {
            break;
        }
        // Many songs are there twice, for example as MP3 and as WAV
        const QString name = song.name.toLower();
        if (shown.contains(name)) {
            continue;
        }
        shown.insert(name);
        auto* pItem = new QTreeWidgetItem(m_pList);
        pItem->setText(kMatch, matchText(candidate.match.score));
        pItem->setText(kSong,
                candilix::isVideoFile(song.path) ? tr("%1  [video]").arg(song.name) : song.name);
        pItem->setText(kBpm, QString::number(candidate.bpm, 'f', 1));
        pItem->setText(kKey, keyText(candidate.key));
        pItem->setText(kReason, reasonText(candidate.match));
        pItem->setForeground(kSong,
                candilix::songColour(candilix::SongKinds::instance()->kind(song.path)));
        pItem->setToolTip(kSong, song.name);
        pItem->setData(0, NextSongList::kIdRole, song.id.toVariant());
        pItem->setData(0, NextSongList::kPathRole, song.path);
        const QColor colour = candidate.match.score >= 0.65 ? QColor(0xFF, 0x8C, 0x24)
                : candidate.match.score >= 0.45             ? QColor(0xFF, 0xCF, 0x9C)
                                                       : QColor(0x9B, 0x9C, 0xA8);
        pItem->setForeground(kMatch, colour);
        if (song.id == selected) {
            m_pList->setCurrentItem(pItem);
        }
    }
}

void WNextSong::load(const QTreeWidgetItem* pItem, int deck) {
    const QString path = pItem->data(0, NextSongList::kPathRole).toString();
    if (deck > 0) {
        m_pPlayerManager->slotLoadToDeck(path, deck);
    } else {
        m_pPlayerManager->slotLoadLocationIntoNextAvailableDeck(path);
    }
}

void WNextSong::playNextInAutomix(TrackId id) {
    auto& playlists =
            m_pLibrary->trackCollectionManager()->internalCollection()->getPlaylistDAO();
    const auto automix = playlists.getPlaylists(PlaylistDAO::PLHT_AUTO_DJ);
    for (const auto& [playlistId, name] : automix) {
        // Move it to the front instead of playing it twice
        playlists.removeTracksFromPlaylistById(playlistId, id);
    }
    playlists.addTracksToAutoDJQueue({id}, PlaylistDAO::AutoDJSendLoc::TOP);
}

void WNextSong::slotContextMenu(const QPoint& point) {
    const auto* pItem = m_pList->itemAt(point);
    if (!pItem) {
        return;
    }
    // The list may be filled again while the menu is open
    const TrackId id(pItem->data(0, NextSongList::kIdRole));
    const QString path = pItem->data(0, NextSongList::kPathRole).toString();
    QMenu menu(this);
    const int decks = candilix::visibleDecks(
            static_cast<int>(ControlObject::get(ConfigKey("[App]", "num_decks"))));
    for (int deck = 1; deck <= decks; ++deck) {
        menu.addAction(tr("Load to Deck %1").arg(deck), this, [this, path, deck] {
            m_pPlayerManager->slotLoadToDeck(path, deck);
        });
    }
    menu.addSeparator();
    menu.addAction(tr("Play next in Automix"), this, [this, id] { playNextInAutomix(id); });
    menu.exec(m_pList->viewport()->mapToGlobal(point));
}
