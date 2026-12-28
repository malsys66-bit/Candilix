#include "candilix/filesearch.h"

#include <QDirIterator>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFileInfo>
#include <QPointer>
#include <QProgressDialog>
#include <QRegularExpression>
#include <QSet>
#include <QTimer>
#include <algorithm>

#include "candilix/karaokefiles.h"
#include "moc_filesearch.cpp"
#include "sources/soundsourceproxy.h"

namespace candilix {

QStringList playableNamePatterns() {
    QStringList patterns = SoundSourceProxy::getSupportedFileNamePatterns();
    patterns << QStringLiteral("*.zip") << QStringLiteral("*.cdg");
    return patterns;
}

bool isPlayable(const QString& path) {
    return isKaraokeContainer(path) || SoundSourceProxy::isFileNameSupported(path);
}

FileSearch::FileSearch(const QString& folder, const QString& words, int maxFiles)
        : m_folder(folder),
          m_words(words.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts)),
          m_maxFiles(maxFiles) {
    setObjectName(QStringLiteral("FileSearch"));
    connect(this, &QThread::finished, this, &QObject::deleteLater);
}

void FileSearch::run() {
    QStringList batch;
    QElapsedTimer sinceBatch;
    sinceBatch.start();
    int count = 0;
    QDirIterator it(m_folder,
            playableNamePatterns(),
            QDir::Files | QDir::Readable,
            QDirIterator::Subdirectories);
    while (!isInterruptionRequested() && count < m_maxFiles && it.hasNext()) {
        const QString path = it.next();
        const auto name = QStringView(path).mid(m_folder.size());
        const bool match = std::all_of(m_words.cbegin(), m_words.cend(), [name](const QString& word) {
            return name.contains(word, Qt::CaseInsensitive);
        });
        // The lyrics of an MP3+G song; its .mp3 is found as well
        if (match && !(m_words.size() && path.endsWith(QLatin1String(".cdg"), Qt::CaseInsensitive))) {
            batch.append(path);
            ++count;
        }
        if (sinceBatch.elapsed() > 200) {
            if (!batch.isEmpty()) {
                emit found(batch);
                batch.clear();
            }
            sinceBatch.start();
        }
    }
    if (!batch.isEmpty()) {
        emit found(batch);
    }
    emit done(!isInterruptionRequested() && count < m_maxFiles);
}

QStringList gatherTracks(QWidget* pParent, const QStringList& paths, int maxFiles) {
    QStringList files;
    QSet<QString> known;
    // Names without the ending, of all songs that are at hand
    QSet<QString> songNames;
    const auto remember = [&songNames](const QStringList& paths) {
        for (const QString& path : paths) {
            if (!isKaraokeContainer(path) && isPlayable(path)) {
                songNames.insert(path.left(path.lastIndexOf(QLatin1Char('.'))).toLower());
            }
        }
    };
    remember(paths);
    const auto add = [&files, &known, &songNames](const QString& path, bool alone) {
        if (!isPlayable(path)) {
            return;
        }
        // An MP3+G song is two files; dragging both must add it only once.
        // Look on the drive only if the sound file isn't among the others.
        QString song = path;
        if (path.endsWith(QStringLiteral(".cdg"), Qt::CaseInsensitive)) {
            if (!alone || songNames.contains(path.chopped(4).toLower())) {
                return;
            }
            song = resolveKaraoke(path);
        }
        if (!song.isEmpty() && !known.contains(song)) {
            known.insert(song);
            files.append(song);
        }
    };

    QPointer<QProgressDialog> pDialog;
    bool stop = false;
    QElapsedTimer timer;
    timer.start();
    for (const QString& path : paths) {
        if (stop || files.size() >= maxFiles) {
            break;
        }
        if (isPlayable(path)) {
            add(path, true);
            continue;
        }
        if (!QFileInfo(path).isDir()) {
            continue;
        }
        QStringList inFolder;
        QEventLoop loop;
        auto* pSearch = new FileSearch(path, QString(), maxFiles - static_cast<int>(files.size()));
        QObject::connect(pSearch, &FileSearch::found, &loop, [&inFolder](const QStringList& found) {
            inFolder.append(found);
        });
        bool finished = false;
        QObject::connect(pSearch, &FileSearch::done, &loop, [&loop, &finished] {
            finished = true;
            loop.quit();
        });
        const QPointer<FileSearch> pRunning(pSearch);
        pSearch->start();
        if (!pDialog) {
            // Most folders are ready before anyone could notice
            QTimer::singleShot(qMax(0, 400 - static_cast<int>(timer.elapsed())),
                    &loop,
                    &QEventLoop::quit);
            loop.exec(QEventLoop::ExcludeUserInputEvents);
        }
        // Still going? The dialog blocks the rest of the window.
        if (!finished) {
            if (!pDialog) {
                pDialog = new QProgressDialog(QObject::tr("Looking for songs..."),
                        QObject::tr("Stop"),
                        0,
                        0,
                        pParent ? pParent->window() : nullptr);
                pDialog->setWindowModality(Qt::WindowModal);
                pDialog->setMinimumDuration(0);
                pDialog->show();
            }
            QObject::connect(pDialog, &QProgressDialog::canceled, &loop, &QEventLoop::quit);
            loop.exec();
            if (!pDialog || pDialog->wasCanceled()) {
                stop = true;
                if (pRunning) {
                    pRunning->requestInterruption();
                }
            }
        }
        inFolder.sort(Qt::CaseInsensitive);
        for (const QString& file : std::as_const(inFolder)) {
            add(file, false);
        }
    }
    delete pDialog;
    return files.mid(0, maxFiles);
}

} // namespace candilix
