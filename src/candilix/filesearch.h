#pragma once

#include <QStringList>
#include <QThread>

class QWidget;

namespace candilix {

/// Files in one folder, or dropped from a folder, are limited to this number
constexpr int kMaxFiles = 2000;

QStringList playableNamePatterns();
bool isPlayable(const QString& path);

/// Reads folders in the background and reports the songs in them. Deletes
/// itself when it has finished; call requestInterruption() to stop it.
class FileSearch : public QThread {
    Q_OBJECT
  public:
    /// Every word must be in the file name or in one of the folders below
    /// `folder`. No words: all songs.
    FileSearch(const QString& folder, const QString& words, int maxFiles);

  signals:
    void found(const QStringList& files);
    void done(bool complete);

  protected:
    void run() override;

  private:
    const QString m_folder;
    const QStringList m_words;
    const int m_maxFiles;
};

/// The songs among these files and in these folders. Folders are read in the
/// background, so that a slow or large drive can't freeze the window. If that
/// takes longer, a small window with a Stop button appears.
QStringList gatherTracks(
        QWidget* pParent, const QStringList& paths, int maxFiles = kMaxFiles);

} // namespace candilix
