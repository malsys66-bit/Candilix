#include "candilix/wfileexplorer.h"

#include <QDir>
#include <QDrag>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QProgressDialog>
#include <QScrollBar>
#include <QSet>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QStyle>
#include <QTimer>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>

#include "candilix/filesearch.h"
#include "control/controlobject.h"
#include "library/dao/playlistdao.h"
#include "library/dao/trackdao.h"
#include "library/library.h"
#include "library/trackcollection.h"
#include "library/trackcollectionmanager.h"
#include "mixer/playerinfo.h"
#include "mixer/playermanager.h"
#include "moc_wfileexplorer.cpp"
#include "track/track.h"
#include "util/dnd.h"

namespace {
const ConfigKey kPathKey("[Candilix]", "explorer_path");
constexpr int kMaxFound = 5000;
// Hours of music, and still added in a few seconds
constexpr int kMaxAutomix = 300;
} // namespace

QStringList FileTreeView::selectedPaths() const {
    QStringList paths;
    if (selectionModel()) {
        const auto rows = selectionModel()->selectedRows();
        for (const QModelIndex& index : rows) {
            paths.append(index.data(candilix::kFilePathRole).toString());
        }
    }
    return paths;
}

void FileTreeView::startDrag(Qt::DropActions) {
    QList<QUrl> urls;
    const auto files = candilix::gatherTracks(this, selectedPaths());
    if (!(QGuiApplication::mouseButtons() & Qt::LeftButton)) {
        return; // let go while a big folder was being read
    }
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
          m_pFileView(new FileTreeView),
          m_pFoundView(new FileTreeView),
          m_pLists(new QStackedWidget(this)),
          m_pSearch(new QLineEdit(this)),
          m_pSearchButton(new QToolButton(this)),
          m_pFoundText(new QLabel(this)) {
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
    // Queued: Automix must have finished switching itself off
    connect(pLibrary,
            &Library::automixQueueEmpty,
            this,
            &WFileExplorer::slotFillAutomix,
            Qt::QueuedConnection);

    auto* pSearchBar = new QHBoxLayout();
    pSearchBar->setSpacing(2);
    m_pSearch->setPlaceholderText(tr("Find songs in this folder"));
    m_pSearch->setClearButtonEnabled(true);
    m_pSearchButton->setText(tr("Search"));
    m_pSearchButton->setToolTip(tr("Searches the open folder and all folders in it"));
    m_pSearchButton->setFocusPolicy(Qt::NoFocus);
    pSearchBar->addWidget(m_pSearch, 1);
    pSearchBar->addWidget(m_pSearchButton);
    connect(m_pSearch, &QLineEdit::returnPressed, this, &WFileExplorer::startSearch);
    connect(m_pSearchButton, &QToolButton::clicked, this, [this] {
        if (m_pRunning) {
            stopSearch();
            m_pFoundText->setText(tr("Stopped. Songs found: %1").arg(m_found.rowCount()));
        } else {
            startSearch();
        }
    });
    connect(m_pSearch, &QLineEdit::textChanged, this, [this](const QString& text) {
        if (text.isEmpty()) {
            closeSearch();
        }
    });
    pBar->addWidget(pUp);
    pBar->addWidget(m_pAddress, 1);
    pBar->addWidget(pPlaces);
    pLayout->addLayout(pBar);
    pLayout->addLayout(pSearchBar);
    m_pFoundText->setObjectName(QStringLiteral("ExplorerFound"));
    m_pFoundText->hide();
    pLayout->addWidget(m_pFoundText);

    // Asked for once. The icon of each single file would have to be read from it.
    m_folders.setIcons(
            m_icons.icon(QFileIconProvider::Drive), m_icons.icon(QFileIconProvider::Folder));
    m_files.setIcons(
            m_icons.icon(QFileIconProvider::Folder), m_icons.icon(QFileIconProvider::File));
    m_pFolderView->setObjectName(QStringLiteral("ExplorerFolders"));
    m_pFolderView->setModel(&m_folders);
    m_pFolderView->setHeaderHidden(true);

    m_pFileView->setObjectName(QStringLiteral("ExplorerFiles"));
    m_pFileView->setModel(&m_files);
    m_pFileView->setRootIsDecorated(false);
    m_pFileView->setItemsExpandable(false);
    m_pFileView->setSortingEnabled(true);
    m_pFileView->sortByColumn(0, Qt::AscendingOrder);
    m_pFileView->header()->setStretchLastSection(false);
    m_pFileView->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_pFileView->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    // Keep the place in the list when the folder has changed on the drive
    connect(&m_files, &QAbstractItemModel::modelAboutToBeReset, this, [this] {
        m_selected = m_pFileView->selectedPaths();
        m_scroll = m_pFileView->verticalScrollBar()->value();
    });
    connect(&m_files,
            &candilix::FileListModel::opened,
            this,
            [this](const QString& path, const QStringList& folders) {
                m_folders.update(path, folders);
                if (!m_pRunning && m_pLists->currentWidget() == m_pFileView) {
                    m_pFoundText->hide();
                }
                if (m_selected.isEmpty() && m_scroll == 0) {
                    return;
                }
                const QSet<QString> selected(m_selected.cbegin(), m_selected.cend());
                QItemSelection selection;
                for (int row = 0; !selected.isEmpty() && row < m_files.rowCount(); ++row) {
                    const QModelIndex index = m_files.index(row, 0);
                    if (selected.contains(m_files.filePath(index))) {
                        selection.select(index, m_files.index(row, 1));
                    }
                }
                m_pFileView->selectionModel()->select(
                        selection, QItemSelectionModel::ClearAndSelect);
                m_pFileView->doItemsLayout();
                m_pFileView->verticalScrollBar()->setValue(m_scroll);
            });
    connect(&m_files, &candilix::FileListModel::failed, this, [this](const QString& path) {
        const QString music = QStandardPaths::writableLocation(QStandardPaths::MusicLocation);
        if (!m_opened && path != music) {
            // The folder of last time is gone, or its drive isn't connected
            m_opened = true;
            openFolder(music);
            return;
        }
        m_pFoundText->show();
        m_pFoundText->setText(tr("This folder can't be opened."));
    });
    connect(&m_folders, &candilix::FolderTreeModel::found, this, [this](const QModelIndex& index) {
        const QSignalBlocker blocker(m_pFolderView->selectionModel());
        m_pFolderView->setCurrentIndex(index);
        m_pFolderView->expand(index);
        m_pFolderView->scrollTo(index);
        m_pFolderView->viewport()->update();
    });

    m_found.setHorizontalHeaderLabels({tr("Name"), tr("Folder")});
    m_pFoundView->setObjectName(QStringLiteral("ExplorerFiles"));
    m_pFoundView->setModel(&m_found);
    m_pFoundView->setRootIsDecorated(false);
    m_pFoundView->header()->setSectionResizeMode(QHeaderView::Stretch);
    m_pFoundView->setTextElideMode(Qt::ElideMiddle);

    for (FileTreeView* pView : {m_pFolderView, m_pFileView, m_pFoundView}) {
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
    m_pLists->addWidget(m_pFileView);
    m_pLists->addWidget(m_pFoundView);
    pSplitter->addWidget(m_pLists);
    pSplitter->setStretchFactor(0, 2);
    pSplitter->setStretchFactor(1, 3);
    pLayout->addWidget(pSplitter, 1);
    using candilix::SongKind;
    const auto word = [](SongKind kind, const QString& text) {
        return QStringLiteral("<span style=\"color:%1\">&#9632; %2</span>")
                .arg(candilix::songColour(kind).name(), text);
    };
    auto* pColours = new QLabel(word(SongKind::Music, tr("Music")) +
                    QStringLiteral("&nbsp;&nbsp; ") + word(SongKind::Karaoke, tr("Karaoke")) +
                    QStringLiteral("&nbsp;&nbsp; ") + word(SongKind::Video, tr("Video")),
            this);
    pColours->setObjectName(QStringLiteral("ExplorerColours"));
    pColours->setTextFormat(Qt::RichText);
    pLayout->addWidget(pColours);
    connect(candilix::SongKinds::instance(), &candilix::SongKinds::changed, this, [this] {
        for (int row = 0; row < m_found.rowCount(); ++row) {
            auto* pItem = m_found.item(row);
            const auto kind = candilix::SongKinds::instance()->kind(
                    pItem->data(candilix::kFilePathRole).toString());
            const QBrush brush(candilix::songColour(kind));
            if (pItem->foreground() != brush) {
                pItem->setForeground(brush);
            }
        }
    });

    connect(m_pFolderView->selectionModel(),
            &QItemSelectionModel::currentChanged,
            this,
            [this](const QModelIndex& index) {
                if (index.isValid()) {
                    m_opened = true;
                    openFolder(m_folders.filePath(index), false);
                }
            });
    connect(m_pFileView, &QAbstractItemView::doubleClicked, this, &WFileExplorer::slotOpen);
    connect(m_pFileView, &FileTreeView::enterPressed, this, &WFileExplorer::slotOpen);
    const auto loadFound = [this](const QModelIndex& index) {
        m_pPlayerManager->slotLoadLocationIntoNextAvailableDeck(
                index.siblingAtColumn(0).data(candilix::kFilePathRole).toString());
    };
    connect(m_pFoundView, &QAbstractItemView::doubleClicked, this, loadFound);
    connect(m_pFoundView, &FileTreeView::enterPressed, this, loadFound);
    connect(m_pFolderView, &FileTreeView::enterPressed, m_pFolderView, &QTreeView::expand);
    connect(m_pAddress, &QLineEdit::returnPressed, this, [this] {
        QString path = QDir::fromNativeSeparators(m_pAddress->text().trimmed());
        if (path.endsWith(QLatin1Char(':'))) {
            path += QLatin1Char('/'); // "C:" is the drive, not the folder last used on it
        }
        path = QDir::cleanPath(path);
        if (QDir::isAbsolutePath(path)) {
            m_opened = true;
            openFolder(path);
            m_pFileView->setFocus();
        } else {
            m_pAddress->setText(QDir::toNativeSeparators(m_path));
        }
    });
    connect(pUp, &QToolButton::clicked, this, [this] {
        openFolder(QFileInfo(m_path).path());
    });

    const QString last = m_pConfig->getValueString(kPathKey);
    openFolder(!last.isEmpty()
                    ? last
                    : QStandardPaths::writableLocation(QStandardPaths::MusicLocation));
}

void WFileExplorer::installKeyboardFilter(QObject* pFilter) {
    m_pFolderView->installEventFilter(pFilter);
    m_pFileView->installEventFilter(pFilter);
    m_pFoundView->installEventFilter(pFilter);
}

void WFileExplorer::addPlace(QMenu* pMenu, int location, const QString& name) {
    const QString path = QStandardPaths::writableLocation(
            static_cast<QStandardPaths::StandardLocation>(location));
    if (!path.isEmpty()) {
        pMenu->addAction(name, this, [this, path] { openFolder(path); });
    }
}

WFileExplorer::~WFileExplorer() {
    stopSearch();
}

void WFileExplorer::startSearch() {
    stopSearch();
    const QString words = m_pSearch->text().trimmed();
    if (words.isEmpty()) {
        m_pSearch->setFocus();
        return;
    }
    m_found.removeRows(0, m_found.rowCount());
    m_pLists->setCurrentWidget(m_pFoundView);
    m_pFoundText->show();
    m_pFoundText->setText(tr("Searching..."));
    m_pSearchButton->setText(tr("Stop"));
    const QString folder = m_path;
    auto* pSearch = new candilix::FileSearch(folder, words, kMaxFound);
    m_pRunning = pSearch;
    connect(pSearch, &candilix::FileSearch::found, this, [this, folder](const QStringList& files) {
        const QIcon icon = m_icons.icon(QFileIconProvider::File);
        for (const QString& file : files) {
            const QFileInfo info(file);
            auto* pName = new QStandardItem(icon, info.fileName());
            pName->setData(file, candilix::kFilePathRole);
            pName->setForeground(candilix::songColour(candilix::SongKinds::instance()->kind(file)));
            pName->setToolTip(QDir::toNativeSeparators(file));
            auto* pFolder = new QStandardItem(
                    QDir::toNativeSeparators(QDir(folder).relativeFilePath(info.path())));
            pFolder->setToolTip(QDir::toNativeSeparators(file));
            m_found.appendRow({pName, pFolder});
        }
        m_pFoundText->setText(tr("Searching... Songs found: %1").arg(m_found.rowCount()));
    });
    connect(pSearch, &candilix::FileSearch::done, this, [this](bool complete) {
        m_pRunning.clear();
        m_pSearchButton->setText(tr("Search"));
        m_pFoundText->setText(complete
                        ? tr("Songs found: %1").arg(m_found.rowCount())
                        : tr("First %1 songs. Add a word to find fewer.").arg(m_found.rowCount()));
    });
    pSearch->start(QThread::LowPriority);
}

void WFileExplorer::stopSearch() {
    if (m_pRunning) {
        // It may be waiting for a slow drive. Don't wait for it; it deletes itself.
        m_pRunning->disconnect(this);
        m_pRunning->requestInterruption();
        m_pRunning.clear();
    }
    m_pSearchButton->setText(tr("Search"));
}

void WFileExplorer::closeSearch() {
    stopSearch();
    m_found.removeRows(0, m_found.rowCount());
    m_pFoundText->hide();
    m_pLists->setCurrentWidget(m_pFileView);
}

void WFileExplorer::openFolder(const QString& path, bool selectInTree) {
    // Nothing here may ask the drive anything; it could take a long time
    if (path.isEmpty() || path == m_path) {
        return;
    }
    m_path = path;
    m_pSearch->clear();
    closeSearch();
    m_pFileView->clearSelection();
    m_pFileView->scrollToTop();
    m_files.open(path);
    m_selected.clear();
    m_scroll = 0;
    m_pAddress->setText(QDir::toNativeSeparators(path));
    m_pConfig->setValue(kPathKey, path);
    if (selectInTree) {
        m_folders.find(path);
    } else {
        m_folders.stopFinding();
    }
}

void WFileExplorer::slotOpen(const QModelIndex& index) {
    if (m_files.isFolder(index)) {
        m_opened = true;
        openFolder(m_files.filePath(index));
        return;
    }
    m_pPlayerManager->slotLoadLocationIntoNextAvailableDeck(m_files.filePath(index));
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

void WFileExplorer::slotFillAutomix() {
    if (m_fillingAutomix) {
        return;
    }
    m_fillingAutomix = true;
    // The songs of the open folder, in the order in which they are listed.
    // A folder that has only folders in it gives the songs in those.
    // Search results come first if they are on the screen.
    const auto* pView = m_pLists->currentWidget() == m_pFoundView ? m_pFoundView : m_pFileView;
    const auto* pModel = pView->model();
    QStringList songs;
    QStringList folders;
    for (int row = 0; row < pModel->rowCount(); ++row) {
        const QModelIndex index = pModel->index(row, 0);
        const QString path = index.data(candilix::kFilePathRole).toString();
        if (pView == m_pFileView && m_files.isFolder(index)) {
            folders.append(path);
        } else {
            songs.append(path);
        }
    }
    if (songs.isEmpty() && folders.isEmpty() && pView == m_pFileView) {
        folders.append(m_path); // still being read
    }
    QStringList files = candilix::gatherTracks(
            this, songs.isEmpty() ? folders : songs, kMaxAutomix);
    // Don't repeat the song that is playing
    const auto loadedTracks = PlayerInfo::instance().getLoadedTracks();
    for (auto it = loadedTracks.constBegin(); it != loadedTracks.constEnd(); ++it) {
        if (it.value() && ControlObject::get(ConfigKey(it.key(), "play")) > 0) {
            files.removeAll(it.value()->getLocation());
        }
    }
    if (files.isEmpty()) {
        QMessageBox::information(window(),
                tr("Automix"),
                tr("There are no songs in the Automix list, and none in the folder "
                   "that is open on the left.\n\nOpen a folder with songs and press "
                   "AUTOMIX again, or drag songs onto Automix in the list."));
    } else {
        addToPlaylist(files, -1);
        ControlObject::set(ConfigKey("[AutoDJ]", "enabled"), 1);
    }
    // A queued signal from a second failure must still find this set
    QTimer::singleShot(0, this, [this] { m_fillingAutomix = false; });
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
    // Folders are read once something has been chosen from the menu
    const QStringList files = pView->selectedPaths();
    QMenu menu(this);
    const int decks = static_cast<int>(ControlObject::get(ConfigKey("[App]", "num_decks")));
    for (int deck = 1; deck <= decks; ++deck) {
        menu.addAction(tr("Load to Deck %1").arg(deck), this, [this, files, deck] {
            const auto songs = candilix::gatherTracks(this, files);
            if (!songs.isEmpty()) {
                m_pPlayerManager->slotLoadToDeck(songs.first(), deck);
            }
        });
    }
    menu.addSeparator();
    menu.addAction(tr("Add to Automix"), this, [this, files] {
        addToPlaylist(candilix::gatherTracks(this, files), -1);
    });
    QMenu* pPlaylists = menu.addMenu(tr("Add to Playlist"));
    const auto playlists = m_pLibrary->trackCollectionManager()
                                   ->internalCollection()
                                   ->getPlaylistDAO()
                                   .getPlaylists(PlaylistDAO::PLHT_NOT_HIDDEN);
    for (const auto& [id, name] : playlists) {
        pPlaylists->addAction(QString(name).replace('&', QStringLiteral("&&")),
                this,
                [this, files, playlistId = id] {
                    addToPlaylist(candilix::gatherTracks(this, files), playlistId);
                });
    }
    pPlaylists->setEnabled(!playlists.isEmpty());
    menu.setEnabled(!files.isEmpty());
    menu.exec(pView->viewport()->mapToGlobal(point));
}
