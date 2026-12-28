#pragma once

#include <QAbstractItemModel>
#include <QAbstractTableModel>
#include <QDateTime>
#include <QIcon>
#include <QList>
#include <QPointer>
#include <QSet>
#include <QStringList>
#include <QThread>
#include <QTimer>
#include <memory>
#include <vector>

#include "candilix/songkind.h"

namespace candilix {

/// The full path of an item. The same number as QFileSystemModel::FilePathRole.
constexpr int kFilePathRole = Qt::UserRole + 1;

struct FolderItem {
    QString name;
    qint64 size = 0;
    bool isFolder = false;
    int nameOrder = 0; // place in the list when sorted by name
    SongKind kind = SongKind::None;
};
using FolderItems = QList<FolderItem>;

/// Lists one folder in the background: its folders and the songs in it.
/// Only names and sizes are read; no file is ever opened. Deletes itself
/// when it has finished.
///
/// The window must never wait for a drive. QFileSystemModel does: it opens
/// every file with an ending it doesn't know, such as .cdg, to find out its
/// type, and that froze the window for minutes in a karaoke folder.
class FolderReader : public QThread {
    Q_OBJECT
  public:
    /// An empty path reads the names of the drives
    explicit FolderReader(const QString& path);
    /// Finish at once if the folder is still as it was at this time
    void onlyIfChangedSince(const QDateTime& time) {
        m_known = time;
    }

  signals:
    void ready(const candilix::FolderItems& items, const QDateTime& changed);
    void unchanged();
    void failed();

  protected:
    void run() override;

  private:
    const QString m_path;
    QDateTime m_known;
};

/// The content of the open folder: name and size.
class FileListModel : public QAbstractTableModel {
    Q_OBJECT
  public:
    explicit FileListModel(QObject* pParent = nullptr);
    ~FileListModel() override;

    void setIcons(const QIcon& folder, const QIcon& file);
    void open(const QString& path);
    QString path() const {
        return m_path;
    }
    bool isFolder(const QModelIndex& index) const;
    QString filePath(const QModelIndex& index) const;

    int rowCount(const QModelIndex& parent = {}) const override;
    int columnCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;
    void sort(int column, Qt::SortOrder order) override;

  signals:
    /// The folders in `path`, each time it has been read
    void opened(const QString& path, const QStringList& folders);
    void failed(const QString& path);

  private:
    void read(bool again);
    void stop();
    void sortItems();

    QString m_path;
    FolderItems m_items;
    QDateTime m_changed;
    QIcon m_folderIcon;
    QIcon m_fileIcon;
    int m_sortColumn = 0;
    Qt::SortOrder m_sortOrder = Qt::AscendingOrder;
    QPointer<FolderReader> m_pReader;
    QTimer m_refresh;
};

/// All drives and the folders in them. A folder is read when it is opened.
class FolderTreeModel : public QAbstractItemModel {
    Q_OBJECT
  public:
    explicit FolderTreeModel(QObject* pParent = nullptr);
    ~FolderTreeModel() override;

    void setIcons(const QIcon& drive, const QIcon& folder);
    QString filePath(const QModelIndex& index) const;
    /// Opens one folder after the other until `path` is in the tree, then
    /// sends found()
    void find(const QString& path);
    void stopFinding() {
        m_find.clear();
    }
    /// Shows new folders and removes deleted ones
    void update(const QString& path, const QStringList& folders);

    QModelIndex index(int row, int column, const QModelIndex& parent = {}) const override;
    QModelIndex parent(const QModelIndex& index) const override;
    int rowCount(const QModelIndex& parent = {}) const override;
    int columnCount(const QModelIndex& parent = {}) const override;
    bool hasChildren(const QModelIndex& parent = {}) const override;
    bool canFetchMore(const QModelIndex& parent) const override;
    void fetchMore(const QModelIndex& parent) override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

  signals:
    void found(const QModelIndex& index);

  private:
    struct Node {
        QString name;
        QString label;
        Node* pParent = nullptr;
        std::vector<std::unique_ptr<Node>> children;
        enum { Unread,
            Reading,
            Read } state = Unread;
    };

    Node* node(const QModelIndex& index) const;
    QModelIndex indexOf(const Node* pNode) const;
    Node* nodeAt(const QString& path, bool nearest) const;
    static QString pathOf(const Node* pNode);
    void read(const QString& path);
    void slotDrives();
    void slotDriveNames(const FolderItems& items);
    void keepFinding();

    std::unique_ptr<Node> m_pRoot;
    QIcon m_driveIcon;
    QIcon m_folderIcon;
    QString m_find;
    QTimer m_drives;
    QSet<FolderReader*> m_readers;
};

} // namespace candilix

Q_DECLARE_METATYPE(candilix::FolderItems)
