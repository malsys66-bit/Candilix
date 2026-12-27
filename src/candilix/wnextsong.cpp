#include "candilix/wnextsong.h"

#include <QComboBox>
#include <QDrag>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMenu>
#include <QMimeData>
#include <QPushButton>
#include <QSqlQuery>
#include <QUrl>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <vector>

#include "analyzer/analyzerscheduledtrack.h"
#include "candilix/nextsong.h"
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

using candilix::KeyMatch;
using candilix::NextSongMatch;

namespace {

const ConfigKey kSourceKey("[Candilix]", "next_song_source");
constexpr int kAllPlaylists = -1;
constexpr int kWholeLibrary = -2;
constexpr int kRows = 5;
enum Column { kMatch, kSong, kBpm, kKey, kReason, kNumColumns };

struct Candidate {
    TrackId id;
    QString path;
    QString name;
    double bpm;
    mixxx::track::io::key::ChromaticKey key;
    NextSongMatch match;
};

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
          m_pAnalyze(new QPushButton(this)),
          m_pList(new NextSongList(this)) {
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
    m_pAnalyze->setFocusPolicy(Qt::NoFocus);
    m_pAnalyze->setToolTip(tr("Measures the tempo and key of the songs that can't be suggested yet"));
    m_pAnalyze->hide();
    pBar->addWidget(pTitle);
    pBar->addWidget(m_pPlaying, 1);
    pBar->addWidget(m_pAnalyze);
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
    connect(m_pAnalyze, &QPushButton::clicked, this, &WNextSong::slotAnalyze);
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
            m_refreshTimer.start();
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

    slotFillSources();
    connect(&m_deckTimer, &QTimer::timeout, this, &WNextSong::slotCheckDeck);
    m_deckTimer.start(500);
}

void WNextSong::installKeyboardFilter(QObject* pFilter) {
    m_pList->installEventFilter(pFilter);
}

void WNextSong::slotFillSources() {
    const int selected = m_pConfig->getValue(kSourceKey, kAllPlaylists);
    m_pSource->clear();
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
    m_pSource->addItem(tr("Whole library"), kWholeLibrary);
    m_pSource->setCurrentIndex(qMax(0, m_pSource->findData(selected)));
    m_refreshTimer.start();
}

void WNextSong::slotCheckDeck() {
    auto& players = PlayerInfo::instance();
    const int deck = players.getCurrentPlayingDeck();
    TrackPointer pTrack;
    double bpm = 0;
    int key = 0;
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
    // Picks up songs as soon as they are analyzed
    if (!m_notAnalyzed.isEmpty() && ++m_ticksSinceRefresh >= 10) {
        refresh();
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
    refresh();
}

void WNextSong::refresh() {
    m_refreshTimer.stop();
    m_ticksSinceRefresh = 0;
    const TrackId selected = m_pList->currentItem()
            ? TrackId(m_pList->currentItem()->data(0, NextSongList::kIdRole))
            : TrackId();
    m_pList->clear();
    m_notAnalyzed.clear();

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
    } else if (source != kWholeLibrary) {
        sql += QStringLiteral("AND Playlists.id = %1").arg(source);
    }
    QSqlQuery query(m_pLibrary->trackCollectionManager()->internalCollection()->database());
    query.setForwardOnly(true);
    if (!query.exec(sql)) {
        LOG_FAILED_QUERY(query);
        return;
    }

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
    int numSongs = 0;
    while (query.next()) {
        ++numSongs;
        Candidate song;
        song.id = TrackId(query.value(0));
        const QString artist = query.value(1).toString();
        const QString title = query.value(2).toString();
        song.bpm = query.value(3).toDouble();
        song.key = KeyUtils::keyFromNumericValue(query.value(4).toInt());
        song.path = query.value(6).toString();
        if (song.bpm <= 0 || song.key == mixxx::track::io::key::INVALID) {
            // Fresh results stay in memory until the song is no longer in use
            if (const auto pTrack = GlobalTrackCacheLocker().lookupTrackById(song.id)) {
                song.bpm = pTrack->getBpm();
                song.key = pTrack->getKey();
            }
        }
        if (song.bpm <= 0 || song.key == mixxx::track::io::key::INVALID) {
            m_notAnalyzed.append(song.id);
        }
        song.name = artist.isEmpty() ? title : artist + QStringLiteral(" - ") + title;
        if (song.bpm <= 0 || query.value(5).toBool() || m_played.contains(song.id) ||
                loaded.contains(song.id) || song.name == playingName) {
            continue;
        }
        song.match = candilix::matchNextSong(m_bpm, playingKey, song.bpm, song.key);
        candidates.push_back(std::move(song));
    }

    m_pAnalyze->setVisible(!m_notAnalyzed.isEmpty());
    m_pAnalyze->setText(m_notAnalyzed.size() == 1
                    ? tr("Analyse 1 song")
                    : tr("Analyse %1 songs").arg(m_notAnalyzed.size()));
    // Exactly as high as the rows, so that the track list keeps its space
    m_pList->setFixedHeight(m_pList->header()->sizeHint().height() +
            (m_pList->fontMetrics().height() + 4) * kRows + 4);
    QString status;
    if (!m_pPlayingTrack) {
        status = tr("Play a song to see what goes with it");
    } else if (m_bpm <= 0) {
        status = tr("Waiting for the tempo of the playing song");
    } else {
        status = tr("to follow %1 BPM, %2").arg(QString::number(m_bpm, 'f', 1), keyText(playingKey));
        if (numSongs == 0) {
            status += tr(": this list is empty");
        } else if (candidates.empty()) {
            status += tr(": no unplayed songs left here");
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
    for (std::size_t i = 0; i < candidates.size() && i < kRows; ++i) {
        const Candidate& song = candidates[i];
        auto* pItem = new QTreeWidgetItem(m_pList);
        pItem->setText(kMatch, matchText(song.match.score));
        pItem->setText(kSong, song.name);
        pItem->setText(kBpm, QString::number(song.bpm, 'f', 1));
        pItem->setText(kKey, keyText(song.key));
        pItem->setText(kReason, reasonText(song.match));
        pItem->setToolTip(kSong, song.name);
        pItem->setData(0, NextSongList::kIdRole, song.id.toVariant());
        pItem->setData(0, NextSongList::kPathRole, song.path);
        const QColor colour = song.match.score >= 0.65 ? QColor(0xFF, 0x8C, 0x24)
                : song.match.score >= 0.45             ? QColor(0xFF, 0xCF, 0x9C)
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
    const int decks = static_cast<int>(ControlObject::get(ConfigKey("[App]", "num_decks")));
    for (int deck = 1; deck <= decks; ++deck) {
        menu.addAction(tr("Load to Deck %1").arg(deck), this, [this, path, deck] {
            m_pPlayerManager->slotLoadToDeck(path, deck);
        });
    }
    menu.addSeparator();
    menu.addAction(tr("Play next in Automix"), this, [this, id] { playNextInAutomix(id); });
    menu.exec(m_pList->viewport()->mapToGlobal(point));
}

void WNextSong::slotAnalyze() {
    QList<AnalyzerScheduledTrack> tracks;
    for (const TrackId& id : std::as_const(m_notAnalyzed)) {
        tracks.append(AnalyzerScheduledTrack(id));
    }
    if (!tracks.isEmpty()) {
        emit m_pLibrary->analyzeTracks(tracks);
        m_pAnalyze->setText(tr("Analysing..."));
    }
}
