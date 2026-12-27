#pragma once

#include <QSet>
#include <QTimer>
#include <QTreeWidget>
#include <QWidget>

#include "preferences/usersettings.h"
#include "track/track_decl.h"
#include "track/trackid.h"
#include "widget/wbasewidget.h"

class Library;
class PlayerManager;
class QComboBox;
class QLabel;
class QPushButton;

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

/// Suggests songs from a playlist that go with the tempo and key of the
/// playing deck.
class WNextSong : public QWidget, public WBaseWidget {
    Q_OBJECT
  public:
    WNextSong(QWidget* pParent,
            UserSettingsPointer pConfig,
            Library* pLibrary,
            PlayerManager* pPlayerManager);

    void installKeyboardFilter(QObject* pFilter);

  private slots:
    void slotCheckDeck();
    void slotFillSources();
    void slotContextMenu(const QPoint& point);
    void slotAnalyze();

  private:
    void refresh();
    void load(const QTreeWidgetItem* pItem, int deck);
    void playNextInAutomix(TrackId id);

    const UserSettingsPointer m_pConfig;
    Library* const m_pLibrary;
    PlayerManager* const m_pPlayerManager;
    QLabel* m_pPlaying;
    QComboBox* m_pSource;
    QPushButton* m_pAnalyze;
    NextSongList* m_pList;
    QTimer m_deckTimer;
    QTimer m_refreshTimer;

    // What the shown suggestions belong to
    TrackPointer m_pPlayingTrack;
    double m_bpm = 0;
    int m_key = 0;
    int m_ticksSinceRefresh = 0;
    QSet<TrackId> m_played;
    QList<TrackId> m_notAnalyzed;
};
