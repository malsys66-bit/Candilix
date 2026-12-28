#include <gtest/gtest.h>

#include <QBrush>
#include <QDir>
#include <QElapsedTimer>
#include <QMap>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include "candilix/filesearch.h"
#include "candilix/foldermodels.h"
#include "test/mixxxtest.h"
#include "test/soundsourceproviderregistration.h"

namespace {

void make(const QString& path) {
    QFile file(path);
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    file.write("x");
}

class CandilixFoldersTest : public MixxxTest, SoundSourceProviderRegistration {};

TEST_F(CandilixFoldersTest, ListsSortsAndRefreshes) {
    QTemporaryDir dir;
    ASSERT_TRUE(QDir(dir.path()).mkpath("Zed"));
    for (const char* name : {"song 9.mp3", "song 2.cdg", "Song 1.zip", "notes.txt"}) {
        make(dir.filePath(name));
    }
    candilix::FileListModel model;
    QSignalSpy opened(&model, &candilix::FileListModel::opened);
    model.open(dir.path());
    ASSERT_TRUE(opened.wait());
    const auto names = [&model] {
        QStringList list;
        for (int row = 0; row < model.rowCount(); ++row) {
            list.append(model.index(row, 0).data().toString());
        }
        return list;
    };
    EXPECT_EQ(names(), QStringList({"Zed", "Song 1.zip", "song 2.cdg", "song 9.mp3"}));
    EXPECT_TRUE(model.isFolder(model.index(0, 0)));
    EXPECT_EQ(model.filePath(model.index(1, 0)), dir.filePath("Song 1.zip"));
    model.sort(0, Qt::DescendingOrder);
    EXPECT_EQ(names(), QStringList({"Zed", "song 9.mp3", "song 2.cdg", "Song 1.zip"}));

    QTest::qSleep(20);
    make(dir.filePath("song 3.mp3"));
    ASSERT_TRUE(opened.wait(9000));
    EXPECT_EQ(model.rowCount(), 5);
}

TEST_F(CandilixFoldersTest, MissingFolder) {
    candilix::FileListModel model;
    QSignalSpy failed(&model, &candilix::FileListModel::failed);
    model.open("/no/such/folder");
    EXPECT_TRUE(failed.wait());
}

TEST_F(CandilixFoldersTest, TreeFindsAFolderDeepDown) {
    QTemporaryDir dir;
    ASSERT_TRUE(QDir(dir.path()).mkpath("one/two/three"));
    const QString root = QFileInfo(dir.path()).canonicalFilePath();
    candilix::FolderTreeModel model;
    QSignalSpy found(&model, &candilix::FolderTreeModel::found);
    model.find(root + "/one/two/three");
    ASSERT_TRUE(found.wait(20000));
    const auto index = found.first().first().value<QModelIndex>();
    EXPECT_EQ(model.filePath(index), root + "/one/two/three");
    EXPECT_EQ(model.filePath(index.parent()), root + "/one/two");
    const QModelIndex two = index.parent();
    model.update(root + "/one/two", {"four", "three"});
    EXPECT_EQ(model.rowCount(two), 2);
    EXPECT_EQ(model.index(1, 0, two).data().toString(), QString("three"));
    model.update(root + "/one/two", {"four"});
    EXPECT_EQ(model.rowCount(two), 1);
}

TEST_F(CandilixFoldersTest, ColoursShowTheKind) {
    QTemporaryDir dir;
    for (const char* name : {"a.mp3", "b.mp3", "B.cdg", "c.zip", "d.mp4", "e Karaoke.mp4"}) {
        make(dir.filePath(name));
    }
    candilix::FileListModel model;
    QSignalSpy opened(&model, &candilix::FileListModel::opened);
    model.open(dir.path());
    ASSERT_TRUE(opened.wait());
    QMap<QString, QColor> colours;
    for (int row = 0; row < model.rowCount(); ++row) {
        const auto index = model.index(row, 0);
        colours[index.data().toString()] =
                index.data(Qt::ForegroundRole).value<QBrush>().color();
    }
    using candilix::SongKind;
    EXPECT_EQ(colours["a.mp3"], candilix::songColour(SongKind::Music));
    EXPECT_EQ(colours["b.mp3"], candilix::songColour(SongKind::Karaoke));
    EXPECT_EQ(colours["c.zip"], candilix::songColour(SongKind::Karaoke));
    EXPECT_EQ(colours["d.mp4"], candilix::songColour(SongKind::Video));
    EXPECT_EQ(colours["e Karaoke.mp4"], candilix::songColour(SongKind::Karaoke));
}

// A karaoke folder must not make the window wait, and no file may be opened
TEST_F(CandilixFoldersTest, LargeKaraokeFolderDoesNotBlock) {
    QTemporaryDir dir;
    for (int i = 0; i < 6000; ++i) {
        make(dir.filePath(QString("Singer - Song %1.cdg").arg(i)));
        make(dir.filePath(QString("Singer - Song %1.mp3").arg(i)));
    }
    candilix::FileListModel model;
    QSignalSpy opened(&model, &candilix::FileListModel::opened);
    qint64 longest = 0;
    QElapsedTimer sinceTick;
    sinceTick.start();
    QTimer tick;
    QObject::connect(&tick, &QTimer::timeout, [&] {
        longest = qMax(longest, sinceTick.restart());
    });
    tick.start(5);
    model.open(dir.path());
    ASSERT_TRUE(opened.wait(20000));
    QTest::qWait(50);
    EXPECT_EQ(model.rowCount(), 12000);
    EXPECT_LT(longest, 200);
    // Both files of a song are one song
    EXPECT_EQ(candilix::gatherTracks(nullptr, {dir.path()}, 100000).size(), 6000);
}

} // namespace
