#pragma once

#include <QFileIconProvider>
#include <QPointer>
#include <QStandardItemModel>
#include <QStringList>
#include <QTreeView>
#include <QWidget>

#include "candilix/filesearch.h"
#include "candilix/foldermodels.h"
#include "preferences/usersettings.h"
#include "util/parented_ptr.h"
#include "widget/wbasewidget.h"

class ControlProxy;
class Library;
class PlayerManager;
class QLabel;
class QLineEdit;
class QMenu;
class QProgressDialog;
class QStackedWidget;
class QToolButton;

/// A tree or list of files whose items can be dragged to decks and playlists.
class FileTreeView : public QTreeView {
    Q_OBJECT
  public:
    using QTreeView::QTreeView;
    /// The selected files and folders
    QStringList selectedPaths() const;

  signals:
    void enterPressed(const QModelIndex& index);

  protected:
    void startDrag(Qt::DropActions supportedActions) override;
    void keyPressEvent(QKeyEvent* pEvent) override;
};

/// Drives and folders on top, the content of the open folder below, in the
/// style of the Windows file explorer.
class WFileExplorer : public QWidget, public WBaseWidget {
    Q_OBJECT
  public:
    WFileExplorer(QWidget* pParent,
            UserSettingsPointer pConfig,
            Library* pLibrary,
            PlayerManager* pPlayerManager);
    ~WFileExplorer() override;

    /// Lets the keyboard shortcuts work while a list has the focus
    void installKeyboardFilter(QObject* pFilter);

  private slots:
    void slotOpen(const QModelIndex& index);
    void slotContextMenu(const QPoint& point);
    void slotAutomixEmpty();
    void slotFourDecks(double value);
    void slotAddingTracks(int done, int total, bool* pCancel);

  private:
    void resizeEvent(QResizeEvent* pEvent) override;
    void emptyHiddenDecks();
    void openFolder(const QString& path, bool selectInTree = true);
    void startSearch();
    void stopSearch();
    void closeSearch();
    void addPlace(QMenu* pMenu, int location, const QString& name);
    void addToPlaylist(const QStringList& paths, int playlistId);

    const UserSettingsPointer m_pConfig;
    Library* const m_pLibrary;
    PlayerManager* const m_pPlayerManager;
    QFileIconProvider m_icons;
    candilix::FolderTreeModel m_folders;
    candilix::FileListModel m_files;
    QLineEdit* m_pAddress;
    FileTreeView* m_pFolderView;
    FileTreeView* m_pFileView;
    FileTreeView* m_pFoundView;
    QStackedWidget* m_pLists;
    QLineEdit* m_pSearch;
    QToolButton* m_pSearchButton;
    QLabel* m_pFoundText;
    QStandardItemModel m_found;
    QPointer<candilix::FileSearch> m_pRunning;
    QString m_path;
    QStringList m_selected;
    int m_scroll{0};
    bool m_opened{false}; // a folder was opened by the user
    QPointer<QProgressDialog> m_pAdding;
    bool m_askingAutomix = false;
    parented_ptr<ControlProxy> m_pFourDecks;
};
