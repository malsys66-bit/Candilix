#include "candilix/wfileexplorer.h"

#include <QDir>
#include <QDirIterator>
#include <QDrag>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMenu>
#include <QMimeData>
#include <QProgressDialog>
#include <QSet>
#include <QSplitter>
#include <QStandardPaths>
#include <QStyle>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>

#include "candilix/karaokefiles.h"
#include "control/controlobject.h"
#include "library/dao/playlistdao.h"
#include "library/dao/trackdao.h"
#include "library/library.h"
#include "library/trackcollection.h"
#include "library/trackcollectionmanager.h"
#include "mixer/playermanager.h"
#include "moc_wfileexplorer.cpp"
#include "sources/soundsourceproxy.h"
#include "util/dnd.h"

namespace {
const ConfigKey kPathKey("[Candilix]", "explorer_path");
// Dragging a whole drive by mistake must not freeze the program
constexpr int kMaxFiles = 2000;

QStringList namePatterns() {
    QStringList patterns = SoundSourceProxy::getSupportedFileNamePatterns();
    patterns << QStringLiteral("*.zip") << QStringLiteral("*.cdg");
    return patterns;
}

bool isPlayable(const QString& path) {
    return candilix::isKaraokeContainer(path) || SoundSourceProxy::isFileNameSupported(path);
}
} // namespace

QStringList FileTreeView::selectedTracks() const {
    const auto* pModel = qobject_cast<const QFileSystemModel*>(model());
    QStringList files;
    QSet<QString> known;
    if (!pModel || !selectionModel()) {
        return files;
    }
    const auto add = [&files, &known](const QString& path) {
        // An MP3+G song is two files; dragging both must add it only once
        if (path.endsWith(QStringLiteral(".cdg"), Qt::CaseInsensitive)) {
            const QString audio = candilix::resolveKaraoke(path);
            if (!audio.isEmpty() && !known.contains(audio)) {
                known.insert(audio);
                files.append(audio);
            }
        } else if (isPlayable(path) && !known.contains(path)) {
            known.insert(path);
            files.append(path);
        }
    };
    const auto rows = selectionModel()->selectedRows();
    for (const QModelIndex& index : rows) {
        const QString path = pModel->filePath(index);
        if (!pModel->isDir(index)) {
            add(path);
            continue;
        }
        QStringList found;
        QDirIterator it(path,
                namePatterns(),
                QDir::Files | QDir::Readable,
                QDirIterator::Subdirectories);
        while (it.hasNext() && found.size() < kMaxFiles) {
            found.append(it.next());
        }
        found.sort(Qt::CaseInsensitive);
        for (const QString& file : std::as_const(found)) {
            add(file);
        }
    }
    return files.mid(0, kMaxFiles);
}

void FileTreeView::startDrag(Qt::DropActions) {
    QList<QUrl> urls;
    const auto files = selectedTracks();
    for (const QString& file : files) {
        urls.append(QUrl::fromLocalFile(file));
    }
    if (urls.isEmpty()) {
        return;
    }
    auto* pMimeData = new QMimeData();
    pMimeData->setUrls(urls);
    auto* pDrag = new QDrag(this);
    pDrag->setMimeData(pMimeData);
    pDrag->setPixmap(QPixmap(QStringLiteral(":/images/library/ic_library_drag_and_drop.svg")));
    pDrag->exec(Qt::CopyAction);
}

void FileTreeView::keyPressEvent(QKeyEvent* pEvent) {
    if ((pEvent->key() == Qt::Key_Return || pEvent->key() == Qt::Key_Enter) &&
            currentIndex().isValid()) {
        emit enterPressed(currentIndex());
        return;
    }
    QTreeView::keyPressEvent(pEvent);
}

WFileExplorer::WFileExplorer(QWidget* pParent,
        UserSettingsPointer pConfig,
        Library* pLibrary,
        PlayerManager* pPlayerManager)
        : QWidget(pParent),
          WBaseWidget(this),
          m_pConfig(pConfig),
          m_pLibrary(pLibrary),
          m_pPlayerManager(pPlayerManager),
          m_pAddress(new QLineEdit(this)),
          m_pFolderView(new FileTreeView),
          m_pFileView(new FileTreeView) {
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    auto* pLayout = new QVBoxLayout(this);
    pLayout->setContentsMargins(0, 0, 0, 0);
    pLayout->setSpacing(2);

    auto* pBar = new QHBoxLayout();
    pBar->setSpacing(2);
    auto* pUp = new QToolButton(this);
    pUp->setIcon(style()->standardIcon(QStyle::SP_FileDialogToParent));
    pUp->setToolTip(tr("Up one folder"));
    pUp->setFocusPolicy(Qt::NoFocus);
    auto* pPlaces = new QToolButton(this);
    pPlaces->setText(tr("Go to"));
    pPlaces->setPopupMode(QToolButton::InstantPopup);
    pPlaces->setFocusPolicy(Qt::NoFocus);
    auto* pPlacesMenu = new QMenu(pPlaces);
    addPlace(pPlacesMenu, QStandardPaths::DesktopLocation, tr("Desktop"));
    addPlace(pPlacesMenu, QStandardPaths::DownloadLocation, tr("Downloads"));
    addPlace(pPlacesMenu, QStandardPaths::DocumentsLocation, tr("Documents"));
    addPlace(pPlacesMenu, QStandardPaths::MusicLocation, tr("Music"));
    addPlace(pPlacesMenu, QStandardPaths::MoviesLocation, tr("Videos"));
    pPlaces->setMenu(pPlacesMenu);
    m_pAddress->setPlaceholderText(tr("Folder"));

    // Reading many new songs takes a while. Show how far it is, and keep the
    // window alive meanwhile.
    connect(&pLibrary->trackCollectionManager()->internalCollection()->getTrackDAO(),
            &TrackDAO::progressAddingTracks,
            this,
            &WFileExplorer::slotAddingTracks,
            Qt::DirectConnection);
    pBar->addWidget(pUp);
    pBar->addWidget(m_pAddress, 1);
    pBar->addWidget(pPlaces);
    pLayout->addLayout(pBar);

    // An empty root path lists every drive, like "This PC"
    // Without this there are no drive, folder and file icons
    m_folders.setIconProvider(&m_icons);
    m_files.setIconProvider(&m_icons);
    m_folders.setFilter(QDir::AllDirs | QDir::Drives | QDir::NoDotAndDotDot);
    m_folders.setOption(QFileSystemModel::DontUseCustomDirectoryIcons);
    m_folders.setRootPath(QString());
    m_pFolderView->setObjectName(QStringLiteral("ExplorerFolders"));
    m_pFolderView->setModel(&m_folders);
    m_pFolderView->setHeaderHidden(true);
    for (int column = 1; column < m_folders.columnCount(); ++column) {
        m_pFolderView->hideColumn(column);
    }

    m_files.setFilter(QDir::AllDirs | QDir::Files | QDir::NoDotAndDotDot);
    m_files.setNameFilters(namePatterns());
    m_files.setNameFilterDisables(false);
    m_files.setOption(QFileSystemModel::DontUseCustomDirectoryIcons);
    m_pFileView->setObjectName(QStringLiteral("ExplorerFiles"));
    m_pFileView->setModel(&m_files);
    m_pFileView->setRootIsDecorated(false);
    m_pFileView->setItemsExpandable(false);
    m_pFileView->setSortingEnabled(true);
    m_pFileView->sortByColumn(0, Qt::AscendingOrder);
    m_pFileView->hideColumn(3); // date
    m_pFileView->header()->setStretchLastSection(false);
    m_pFileView->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_pFileView->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_pFileView->hideColumn(2); // type, clear from the icon and ending

    for (FileTreeView* pView : {m_pFolderView, m_pFileView}) {
        pView->setUniformRowHeights(true);
        pView->setSelectionMode(QAbstractItemView::ExtendedSelection);
        pView->setDragEnabled(true);
        pView->setDragDropMode(QAbstractItemView::DragOnly);
        pView->setEditTriggers(QAbstractItemView::NoEditTriggers);
        pView->setExpandsOnDoubleClick(pView == m_pFolderView);
        pView->setContextMenuPolicy(Qt::CustomContextMenu);
        pView->setAttribute(Qt::WA_MacShowFocusRect, false);
        connect(pView,
                &QWidget::customContextMenuRequested,
                this,
                &WFileExplorer::slotContextMenu);
    }
    m_pFolderView->setSelectionMode(QAbstractItemView::SingleSelection);
    auto* pSplitter = new QSplitter(Qt::Vertical, this);
    pSplitter->setChildrenCollapsible(false);
    pSplitter->addWidget(m_pFolderView);
    pSplitter->addWidget(m_pFileView);
    pSplitter->setStretchFactor(0, 2);
    pSplitter->setStretchFactor(1, 3);
    pLayout->addWidget(pSplitter, 1);

    connect(m_pFolderView->selectionModel(),
            &QItemSelectionModel::currentChanged,
            this,
            [this](const QModelIndex& index) {
                if (index.isValid()) {
                    openFolder(m_folders.filePath(index), false);
                }
            });
    connect(m_pFileView, &QAbstractItemView::doubleClicked, this, &WFileExplorer::slotOpen);
    connect(m_pFileView, &FileTreeView::enterPressed, this, &WFileExplorer::slotOpen);
    connect(m_pFolderView, &FileTreeView::enterPressed, m_pFolderView, &QTreeView::expand);
    connect(m_pAddress, &QLineEdit::returnPressed, this, [this] {
        const QFileInfo info(QDir::fromNativeSeparators(m_pAddress->text().trimmed()));
        if (info.isDir()) {
            openFolder(info.absoluteFilePath());
            m_pFileView->setFocus();
        } else {
            m_pAddress->setText(QDir::toNativeSeparators(m_path));
        }
    });
    connect(pUp, &QToolButton::clicked, this, [this] {
        QDir folder(m_path);
        if (folder.cdUp()) {
            openFolder(folder.absolutePath());
        }
    });

    const QString last = m_pConfig->getValueString(kPathKey);
    openFolder(!last.isEmpty() && QFileInfo(last).isDir()
                    ? last
                    : QStandardPaths::writableLocation(QStandardPaths::MusicLocation));
}

void WFileExplorer::installKeyboardFilter(QObject* pFilter) {
    m_pFolderView->installEventFilter(pFilter);
    m_pFileView->installEventFilter(pFilter);
}

void WFileExplorer::addPlace(QMenu* pMenu, int location, const QString& name) {
    const QString path = QStandardPaths::writableLocation(
            static_cast<QStandardPaths::StandardLocation>(location));
    if (!path.isEmpty()) {
        pMenu->addAction(name, this, [this, path] { openFolder(path); });
    }
}

void WFileExplorer::openFolder(const QString& path, bool selectInTree) {
    if (path.isEmpty() || path == m_path || !QFileInfo(path).isDir()) {
        return;
    }
    m_path = path;
    m_pFileView->clearSelection();
    m_pFileView->setRootIndex(m_files.setRootPath(path));
    m_pFileView->scrollToTop();
    m_pAddress->setText(QDir::toNativeSeparators(path));
    m_pConfig->setValue(kPathKey, path);
    if (selectInTree) {
        const QModelIndex index = m_folders.index(path);
        m_pFolderView->setCurrentIndex(index);
        m_pFolderView->expand(index);
        m_pFolderView->scrollTo(index);
    }
}

void WFileExplorer::slotOpen(const QModelIndex& index) {
    if (m_files.isDir(index)) {
        openFolder(m_files.filePath(index));
        return;
    }
    const auto files = m_pFileView->selectedTracks();
    if (!files.isEmpty()) {
        m_pPlayerManager->slotLoadLocationIntoNextAvailableDeck(files.first());
    }
}

void WFileExplorer::addToPlaylist(const QStringList& paths, int playlistId) {
    QList<QUrl> urls;
    for (const QString& path : paths) {
        urls.append(QUrl::fromLocalFile(path));
    }
    auto* pTracks = m_pLibrary->trackCollectionManager();
    const QList<TrackId> ids = pTracks->resolveTrackIdsFromUrls(urls, true);
    if (ids.isEmpty()) {
        return;
    }
    PlaylistDAO& playlists = pTracks->internalCollection()->getPlaylistDAO();
    if (playlistId < 0) {
        playlists.addTracksToAutoDJQueue(ids, PlaylistDAO::AutoDJSendLoc::BOTTOM);
    } else {
        playlists.appendTracksToPlaylist(ids, playlistId);
    }
}

void WFileExplorer::slotAddingTracks(int done, int total, bool* pCancel) {
    if (done >= total) {
        delete m_pAdding;
        return;
    }
    if (!m_pAdding) {
        m_pAdding = new QProgressDialog(
                tr("Adding songs to the library..."), tr("Stop"), 0, total, window());
        m_pAdding->setWindowTitle(tr("Adding songs"));
        m_pAdding->setWindowModality(Qt::WindowModal);
        m_pAdding->setMinimumDuration(700);
        m_pAdding->setAutoReset(false);
        m_pAdding->setAutoClose(false);
    }
    // This also lets the window redraw
    m_pAdding->setValue(done);
    if (m_pAdding && m_pAdding->wasCanceled()) {
        *pCancel = true;
    }
}

void WFileExplorer::slotContextMenu(const QPoint& point) {
    auto* pView = qobject_cast<FileTreeView*>(sender());
    if (!pView || !pView->indexAt(point).isValid()) {
        return;
    }
    const QStringList files = pView->selectedTracks();
    QMenu menu(this);
    const int decks = static_cast<int>(ControlObject::get(ConfigKey("[App]", "num_decks")));
    for (int deck = 1; deck <= decks; ++deck) {
        menu.addAction(tr("Load to Deck %1").arg(deck), this, [this, files, deck] {
            m_pPlayerManager->slotLoadToDeck(files.first(), deck);
        });
    }
    menu.addSeparator();
    menu.addAction(tr("Add to Automix"), this, [this, files] { addToPlaylist(files, -1); });
    QMenu* pPlaylists = menu.addMenu(tr("Add to Playlist"));
    const auto playlists = m_pLibrary->trackCollectionManager()
                                   ->internalCollection()
                                   ->getPlaylistDAO()
                                   .getPlaylists(PlaylistDAO::PLHT_NOT_HIDDEN);
    for (const auto& [id, name] : playlists) {
        pPlaylists->addAction(QString(name).replace('&', QStringLiteral("&&")),
                this,
                [this, files, playlistId = id] { addToPlaylist(files, playlistId); });
    }
    pPlaylists->setEnabled(!playlists.isEmpty());
    menu.setEnabled(!files.isEmpty());
    menu.exec(pView->viewport()->mapToGlobal(point));
}
