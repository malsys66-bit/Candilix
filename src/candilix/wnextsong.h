#pragma once

#include <QFile>
#include <QFutureWatcher>
#include <QSet>
#include <QTimer>
#include <QTreeWidget>
#include <QWidget>
#include <memory>
#include <vector>

#include "analyzer/trackanalysisscheduler.h"
#include "preferences/usersettings.h"
#include "track/track_decl.h"
#include "track/keys.h"
#include "track/trackid.h"
#include "widget/wbasewidget.h"

class Library;
class PlayerManager;
class QComboBox;
class QLabel;
class QPushButton;

/// What has to be known about a song to suggest it
struct NextSongInfo {
    TrackId id;
    QString path;
    QString name;
    double bpm;
    mixxx::track::io::key::ChromaticKey key;
    bool played;
};
using NextSongInfos = std::shared_ptr<const std::vector<NextSongInfo>>;

/// The rows can be dragged to decks and playlists.
class NextSongList : public QTreeWidget {
    Q_OBJECT
  public:
    using QTreeWidget::QTreeWidget;
    static constexpr int kIdRole = Qt::UserRole;
    static constexpr int kPathRole = Qt::UserRole + 1;

  protected:
    void startDrag(Qt::DropActions supportedActions) override;
};

/// Suggests songs that go with the tempo and key of the playing deck, from all
/// songs and videos in the library or from a playlist. Measures the tempo and
/// key of all songs in the background.
class WNextSong : public QWidget, public WBaseWidget {
    Q_OBJECT
  public:
    WNextSong(QWidget* pParent,
            UserSettingsPointer pConfig,
            Library* pLibrary,
            PlayerManager* pPlayerManager);
    ~WNextSong() override;

    void installKeyboardFilter(QObject* pFilter);

  private slots:
    void slotCheckDeck();
    void slotFillSources();
    void slotContextMenu(const QPoint& point);
    void slotMeasureClicked();
    void slotFillScanMenu();

  private:
    /// Reads all songs in the background, then shows the suggestions
    void refresh();
    void slotSongsRead();
    /// Ranks the songs that were read last
    void showSuggestions();
    /// Measuring waits while music plays
    void setWaiting(bool wait);
    /// Measures all songs that have no tempo or key yet
    void measure();
    void measured(TrackId id);
    void updateMeasureButton();
    void addFolder(const QString& path);
    void load(const QTreeWidgetItem* pItem, int deck);
    void playNextInAutomix(TrackId id);

    const UserSettingsPointer m_pConfig;
    Library* const m_pLibrary;
    PlayerManager* const m_pPlayerManager;
    QLabel* m_pPlaying;
    QComboBox* m_pSource;
    QPushButton* m_pMeasure;
    QPushButton* m_pScan;
    NextSongList* m_pList;
    QTimer m_deckTimer;
    QTimer m_refreshTimer;

    // What the shown suggestions belong to
    TrackPointer m_pPlayingTrack;
    double m_bpm = 0;
    int m_key = 0;
    QSet<TrackId> m_played;

    TrackAnalysisScheduler::Pointer m_pScheduler;
    QTimer m_measureTimer;
    QFile m_triedFile;
    QSet<int> m_tried; // no tempo can be found in some files; try only once
    int m_toMeasure = 0;
    int m_numMeasured = 0;
    bool m_scanning = false;
    bool m_waiting = false;
    int m_quietTicks = 0;

    NextSongInfos m_pSongs;
    QFutureWatcher<NextSongInfos> m_reader;
    bool m_readAgain = false;
    QSet<TrackId> m_fresh; // measured, but maybe not saved yet
};
