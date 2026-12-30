#include "candilix/foldermodels.h"

#include <QBrush>
#include <QCollator>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QLocale>
#include <QStorageInfo>
#include <algorithm>
#include <utility>

#include "candilix/filesearch.h"
#include "moc_foldermodels.cpp"

namespace candilix {

namespace {
constexpr int kRefreshMillis = 4000;

/// "file 2" comes before "file 10"
QCollator byName() {
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    return collator;
}

bool sameName(const QString& a, const QString& b) {
#ifdef Q_OS_WIN
    return a.compare(b, Qt::CaseInsensitive) == 0;
#else
    return a == b;
#endif
}

QString join(const QString& folder, const QString& name) {
    if (folder.endsWith(QLatin1Char('/'))) {
        return folder + name;
    }
    return folder + QLatin1Char('/') + name;
}
} // namespace

FolderReader::FolderReader(const QString& path)
        : m_path(path) {
    qRegisterMetaType<candilix::FolderItems>();
    setObjectName(QStringLiteral("FolderReader"));
    connect(this, &QThread::finished, this, &QObject::deleteLater);
}

void FolderReader::run() {
    FolderItems items;
    if (m_path.isEmpty()) {
        const auto drives = QDir::drives();
        for (const QFileInfo& drive : drives) {
            if (isInterruptionRequested()) {
                return;
            }
            // Asking a sleeping or missing network drive can take a long time
            const QStorageInfo storage(drive.absoluteFilePath());
            const QString label = storage.isValid() ? storage.name()
                                                    : QString();
            items.append({drive.absoluteFilePath() + QLatin1Char('\n') + label, 0, true, 0});
        }
        emit ready(items, {});
        return;
    }
    const QFileInfo info(m_path);
    if (!info.isDir()) {
        emit failed();
        return;
    }
    const QDateTime changed = info.lastModified();
    if (m_known.isValid() && changed == m_known) {
        emit unchanged();
        return;
    }
    QDirIterator it(m_path,
            playableNamePatterns(),
            QDir::AllDirs | QDir::Files | QDir::NoDotAndDotDot);
    while (it.hasNext()) {
        if (isInterruptionRequested()) {
            return;
        }
        it.next();
        const QFileInfo item = it.fileInfo();
        const bool isFolder = item.isDir();
        items.append({it.fileName(), isFolder ? 0 : item.size(), isFolder, 0});
    }
    // An MP3 with a .cdg of the same name is a karaoke song
    QSet<QString> lyrics;
    for (const FolderItem& item : std::as_const(items)) {
        if (!item.isFolder && item.name.endsWith(QLatin1String(".cdg"), Qt::CaseInsensitive)) {
            lyrics.insert(item.name.chopped(4).toLower());
        }
    }
    for (FolderItem& item : items) {
        if (!item.isFolder) {
            const auto name = item.name.left(item.name.lastIndexOf(QLatin1Char('.'))).toLower();
            item.kind = lyrics.contains(name) ? SongKind::Karaoke : kindFromName(item.name);
        }
    }
    const QCollator collator = byName();
    std::vector<std::pair<QCollatorSortKey, FolderItem>> sorted;
    sorted.reserve(items.size());
    for (const FolderItem& item : std::as_const(items)) {
        sorted.emplace_back(collator.sortKey(item.name), item);
    }
    std::stable_sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) {
        if (a.second.isFolder != b.second.isFolder) {
            return a.second.isFolder;
        }
        return a.first < b.first;
    });
    items.clear();
    for (auto& [key, item] : sorted) {
        item.nameOrder = static_cast<int>(items.size());
        items.append(item);
    }
    if (!isInterruptionRequested()) {
        emit ready(items, changed);
    }
}

FileListModel::FileListModel(QObject* pParent)
        : QAbstractTableModel(pParent) {
    m_refresh.setInterval(kRefreshMillis);
    connect(&m_refresh, &QTimer::timeout, this, [this] {
        if (!m_pReader && m_changed.isValid()) {
            read(true);
        }
    });
    m_refresh.start();
}

FileListModel::~FileListModel() {
    stop();
}

void FileListModel::setIcons(const QIcon& folder, const QIcon& file) {
    m_folderIcon = folder;
    m_fileIcon = file;
}

void FileListModel::stop() {
    if (m_pReader) {
        // It may be waiting for a slow drive. Don't wait for it; it deletes itself.
        m_pReader->disconnect(this);
        m_pReader->requestInterruption();
        m_pReader.clear();
    }
}

void FileListModel::open(const QString& path) {
    stop();
    beginResetModel();
    m_path = path;
    m_items.clear();
    m_changed = {};
    endResetModel();
    read(false);
}

void FileListModel::read(bool again) {
    auto* pReader = new FolderReader(m_path);
    if (again) {
        pReader->onlyIfChangedSince(m_changed);
    }
    m_pReader = pReader;
    connect(pReader,
            &FolderReader::ready,
            this,
            [this](const FolderItems& items, const QDateTime& changed) {
                m_pReader.clear();
                m_changed = changed;
                beginResetModel();
                m_items = items;
                sortItems();
                endResetModel();
                QStringList folders;
                for (const FolderItem& item : items) {
                    if (item.isFolder) {
                        folders.append(item.name);
                    }
                }
                emit opened(m_path, folders);
            });
    connect(pReader, &FolderReader::unchanged, this, [this] { m_pReader.clear(); });
    connect(pReader, &FolderReader::failed, this, [this] {
        m_pReader.clear();
        m_changed = {};
        emit failed(m_path);
    });
    pReader->start(QThread::LowPriority);
}

bool FileListModel::isFolder(const QModelIndex& index) const {
    return index.isValid() && m_items.at(index.row()).isFolder;
}

QString FileListModel::filePath(const QModelIndex& index) const {
    return index.isValid() ? join(m_path, m_items.at(index.row()).name) : QString();
}

int FileListModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_items.size());
}

int FileListModel::columnCount(const QModelIndex&) const {
    return 2;
}

QVariant FileListModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid()) {
        return {};
    }
    const FolderItem& item = m_items.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
        if (index.column() == 0) {
            return item.name;
        }
        return item.isFolder ? QString() : QLocale().formattedDataSize(item.size);
    case Qt::ToolTipRole:
        return QDir::toNativeSeparators(filePath(index));
    case Qt::DecorationRole:
        return index.column() == 0 ? QVariant(item.isFolder ? m_folderIcon : m_fileIcon)
                                   : QVariant();
    case Qt::TextAlignmentRole:
        return index.column() == 1 ? QVariant(Qt::AlignRight | Qt::AlignVCenter) : QVariant();
    case Qt::ForegroundRole:
        return index.column() == 0 && item.kind != SongKind::None
                ? QVariant(QBrush(songColour(item.kind)))
                : QVariant();
    case kFilePathRole:
        return filePath(index);
    default:
        return {};
    }
}

QVariant FileListModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (orientation == Qt::Horizontal && role == Qt::DisplayRole) {
        return section == 0 ? tr("Name") : tr("Size");
    }
    return QAbstractTableModel::headerData(section, orientation, role);
}

Qt::ItemFlags FileListModel::flags(const QModelIndex& index) const {
    return index.isValid() ? Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsDragEnabled |
                    Qt::ItemNeverHasChildren
                           : Qt::NoItemFlags;
}

void FileListModel::sort(int column, Qt::SortOrder order) {
    m_sortColumn = column;
    m_sortOrder = order;
    beginResetModel();
    sortItems();
    endResetModel();
}

void FileListModel::sortItems() {
    const bool up = m_sortOrder == Qt::AscendingOrder;
    const bool bySize = m_sortColumn == 1;
    std::sort(m_items.begin(), m_items.end(), [up, bySize](const FolderItem& a, const FolderItem& b) {
        if (a.isFolder != b.isFolder) {
            return a.isFolder;
        }
        if (bySize && a.size != b.size) {
            return up ? a.size < b.size : a.size > b.size;
        }
        return up || bySize ? a.nameOrder < b.nameOrder : a.nameOrder > b.nameOrder;
    });
}

FolderTreeModel::FolderTreeModel(QObject* pParent)
        : QAbstractItemModel(pParent),
          m_pRoot(std::make_unique<Node>()) {
    m_pRoot->state = Node::Read;
    slotDrives();
    // Memory sticks come and go. This only asks Windows for the letters.
    m_drives.setInterval(kRefreshMillis);
    connect(&m_drives, &QTimer::timeout, this, &FolderTreeModel::slotDrives);
    m_drives.start();
}

FolderTreeModel::~FolderTreeModel() {
    for (FolderReader* pReader : std::as_const(m_readers)) {
        pReader->disconnect(this);
        pReader->requestInterruption();
    }
}

void FolderTreeModel::setIcons(const QIcon& drive, const QIcon& folder) {
    m_driveIcon = drive;
    m_folderIcon = folder;
}

void FolderTreeModel::slotDrives() {
    QStringList drives;
    const auto infos = QDir::drives();
    for (const QFileInfo& drive : infos) {
        drives.append(drive.filePath());
    }
    QStringList known;
    for (const auto& pChild : m_pRoot->children) {
        known.append(pChild->name);
    }
    if (drives == known) {
        return;
    }
    update(QString(), drives);
    read(QString());
}

void FolderTreeModel::slotDriveNames(const FolderItems& items) {
    for (const FolderItem& item : items) {
        const QString drive = item.name.section(QLatin1Char('\n'), 0, 0);
        const QString label = item.name.section(QLatin1Char('\n'), 1);
        for (const auto& pChild : m_pRoot->children) {
            if (sameName(pChild->name, drive) && !label.isEmpty()) {
                pChild->label = QStringLiteral("%1 (%2)").arg(
                        label, drive.length() > 1 ? drive.chopped(1) : drive);
                const QModelIndex index = indexOf(pChild.get());
                emit dataChanged(index, index);
            }
        }
    }
}

FolderTreeModel::Node* FolderTreeModel::node(const QModelIndex& index) const {
    return index.isValid() ? static_cast<Node*>(index.internalPointer()) : m_pRoot.get();
}

QModelIndex FolderTreeModel::indexOf(const Node* pNode) const {
    if (!pNode || !pNode->pParent) {
        return {};
    }
    const auto& siblings = pNode->pParent->children;
    const auto it = std::find_if(siblings.cbegin(), siblings.cend(), [pNode](const auto& p) {
        return p.get() == pNode;
    });
    return createIndex(static_cast<int>(it - siblings.cbegin()), 0, const_cast<Node*>(pNode));
}

QString FolderTreeModel::pathOf(const Node* pNode) {
    if (!pNode->pParent) {
        return {};
    }
    // Drives are "C:/" (or "/"), and nothing is above them
    return pNode->pParent->pParent ? join(pathOf(pNode->pParent), pNode->name) : pNode->name;
}

FolderTreeModel::Node* FolderTreeModel::nodeAt(const QString& path, bool nearest) const {
    Node* pNode = nullptr;
    for (const auto& pDrive : m_pRoot->children) {
        if (path.startsWith(pDrive->name, Qt::CaseInsensitive)) {
            pNode = pDrive.get();
        }
    }
    if (!pNode) {
        return nullptr;
    }
    const QStringList names =
            path.mid(pNode->name.size()).split(QLatin1Char('/'), Qt::SkipEmptyParts);
    for (const QString& name : names) {
        const auto it = std::find_if(pNode->children.cbegin(),
                pNode->children.cend(),
                [&name](const auto& p) { return sameName(p->name, name); });
        if (it == pNode->children.cend()) {
            return nearest ? pNode : nullptr;
        }
        pNode = it->get();
    }
    return pNode;
}

QString FolderTreeModel::filePath(const QModelIndex& index) const {
    return index.isValid() ? pathOf(node(index)) : QString();
}

void FolderTreeModel::read(const QString& path) {
    auto* pReader = new FolderReader(path);
    m_readers.insert(pReader);
    connect(pReader, &FolderReader::ready, this, [this, path](const FolderItems& items) {
        if (path.isEmpty()) {
            slotDriveNames(items);
            return;
        }
        QStringList folders;
        for (const FolderItem& item : items) {
            if (item.isFolder) {
                folders.append(item.name);
            }
        }
        if (Node* pNode = nodeAt(path, false)) {
            pNode->state = Node::Read;
            update(path, folders);
        }
        keepFinding();
    });
    connect(pReader, &FolderReader::failed, this, [this, path] {
        // An empty drive, or no permission. Can be tried again.
        if (Node* pNode = nodeAt(path, false)) {
            pNode->state = Node::Unread;
        }
        m_find.clear();
    });
    connect(pReader, &QThread::finished, this, [this, pReader] { m_readers.remove(pReader); });
    pReader->start(QThread::LowPriority);
}

void FolderTreeModel::update(const QString& path, const QStringList& folders) {
    Node* pNode = path.isEmpty() ? m_pRoot.get() : nodeAt(path, false);
    if (!pNode || pNode->state != Node::Read) {
        return;
    }
    const QModelIndex index = indexOf(pNode);
    auto& children = pNode->children;
    const QSet<QString> wanted(folders.cbegin(), folders.cend());
    for (int row = static_cast<int>(children.size()) - 1; row >= 0; --row) {
        if (!wanted.contains(children[row]->name)) {
            beginRemoveRows(index, row, row);
            children.erase(children.begin() + row);
            endRemoveRows();
        }
    }
    const auto make = [pNode](const QString& name) {
        auto pChild = std::make_unique<Node>();
        pChild->name = name;
        pChild->pParent = pNode;
        return pChild;
    };
    if (children.empty() && !folders.isEmpty()) {
        beginInsertRows(index, 0, static_cast<int>(folders.size()) - 1);
        children.reserve(folders.size());
        for (const QString& name : folders) {
            children.push_back(make(name));
        }
        endInsertRows();
        return;
    }
    // What is left is in the same order as `folders`
    for (int row = 0; row < folders.size(); ++row) {
        if (row < static_cast<int>(children.size()) && children[row]->name == folders.at(row)) {
            continue;
        }
        beginInsertRows(index, row, row);
        children.insert(children.begin() + row, make(folders.at(row)));
        endInsertRows();
    }
}

void FolderTreeModel::find(const QString& path) {
    m_find = path;
    keepFinding();
}

void FolderTreeModel::keepFinding() {
    if (m_find.isEmpty()) {
        return;
    }
    Node* pNode = nodeAt(m_find, true);
    if (!pNode) {
        m_find.clear();
        return;
    }
    const bool there = nodeAt(m_find, false) != nullptr;
    if (!there && pNode->state != Node::Read) {
        fetchMore(indexOf(pNode));
        return; // comes back here when it has been read
    }
    // Hidden folders are not in the tree; the folder above is the best there is
    m_find.clear();
    emit found(indexOf(pNode));
}

QModelIndex FolderTreeModel::index(int row, int column, const QModelIndex& parent) const {
    const Node* pParent = node(parent);
    if (column != 0 || row < 0 || row >= static_cast<int>(pParent->children.size())) {
        return {};
    }
    return createIndex(row, 0, pParent->children[row].get());
}

QModelIndex FolderTreeModel::parent(const QModelIndex& index) const {
    return index.isValid() ? indexOf(node(index)->pParent) : QModelIndex();
}

int FolderTreeModel::rowCount(const QModelIndex& parent) const {
    return static_cast<int>(node(parent)->children.size());
}

int FolderTreeModel::columnCount(const QModelIndex&) const {
    return 1;
}

bool FolderTreeModel::hasChildren(const QModelIndex& parent) const {
    const Node* pNode = node(parent);
    return pNode->state != Node::Read || !pNode->children.empty();
}

bool FolderTreeModel::canFetchMore(const QModelIndex& parent) const {
    return node(parent)->state == Node::Unread;
}

void FolderTreeModel::fetchMore(const QModelIndex& parent) {
    Node* pNode = node(parent);
    if (pNode->state == Node::Unread) {
        pNode->state = Node::Reading;
        read(pathOf(pNode));
    }
}

QVariant FolderTreeModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid()) {
        return {};
    }
    const Node* pNode = node(index);
    const bool isDrive = pNode->pParent == m_pRoot.get();
    switch (role) {
    case Qt::DisplayRole:
        if (!pNode->label.isEmpty()) {
            return pNode->label;
        }
        return isDrive && pNode->name.length() > 1 ? pNode->name.chopped(1) : pNode->name;
    case Qt::DecorationRole:
        return isDrive ? m_driveIcon : m_folderIcon;
    case Qt::ToolTipRole:
        return QDir::toNativeSeparators(pathOf(pNode));
    case kFilePathRole:
        return pathOf(pNode);
    default:
        return {};
    }
}

} // namespace candilix
