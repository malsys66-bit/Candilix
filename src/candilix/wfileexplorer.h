#pragma once

#include <QFileIconProvider>
#include <QFileSystemModel>
#include <QPointer>
#include <QStringList>
#include <QTreeView>
#include <QWidget>

#include "preferences/usersettings.h"
#include "widget/wbasewidget.h"

class Library;
class PlayerManager;
class QLineEdit;
class QMenu;
class QProgressDialog;
class QToolButton;

/// A tree or list of files whose items can be dragged to decks and playlists.
class FileTreeView : public QTreeView {
    Q_OBJECT
  public:
    using QTreeView::QTreeView;
    /// The playable files in the selection. Folders give the files in them.
    QStringList selectedTracks() const;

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

    /// Lets the keyboard shortcuts work while a list has the focus
    void installKeyboardFilter(QObject* pFilter);

  private slots:
    void slotOpen(const QModelIndex& index);
    void slotContextMenu(const QPoint& point);
    void slotAddingTracks(int done, int total, bool* pCancel);

  private:
    void openFolder(const QString& path, bool selectInTree = true);
    void addPlace(QMenu* pMenu, int location, const QString& name);
    void addToPlaylist(const QStringList& paths, int playlistId);

    const UserSettingsPointer m_pConfig;
    Library* const m_pLibrary;
    PlayerManager* const m_pPlayerManager;
    QFileIconProvider m_icons;
    QFileSystemModel m_folders;
    QFileSystemModel m_files;
    QLineEdit* m_pAddress;
    FileTreeView* m_pFolderView;
    FileTreeView* m_pFileView;
    QString m_path;
    QPointer<QProgressDialog> m_pAdding;
};
