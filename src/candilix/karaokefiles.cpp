#include "candilix/karaokefiles.h"

#include <zlib.h>

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QtEndian>
#include <cstring>
#include <optional>
#include <utility>

#include "util/cmdlineargs.h"
#include "util/logger.h"

namespace candilix {

namespace {

const mixxx::Logger kLogger("Karaoke");

// Far above any real song; stops damaged or hostile zips from filling the disk.
constexpr quint32 kMaxEntrySize = 500u * 1024 * 1024;

const QStringList kAudioSuffixes = {
        QStringLiteral("mp3"),
        QStringLiteral("flac"),
        QStringLiteral("wav"),
        QStringLiteral("ogg"),
        QStringLiteral("m4a"),
        QStringLiteral("mp4"),
};

struct Entry {
    QString suffix;
    quint16 flags;
    quint16 method;
    quint32 packedSize;
    quint32 size;
    quint32 crc;
    quint32 offset;
};

quint16 u16(const char* p) {
    return qFromLittleEndian<quint16>(p);
}
quint32 u32(const char* p) {
    return qFromLittleEndian<quint32>(p);
}

QList<Entry> readEntries(QFile* pFile) {
    QList<Entry> entries;
    const qint64 size = pFile->size();
    const qint64 tailSize = qMin<qint64>(size, 65535 + 22);
    pFile->seek(size - tailSize);
    const QByteArray tail = pFile->read(tailSize);
    const qsizetype end = tail.lastIndexOf(QByteArrayLiteral("PK\x05\x06"));
    if (end < 0 || end + 22 > tail.size()) {
        return entries;
    }
    const quint32 directorySize = u32(tail.constData() + end + 12);
    const quint32 directoryOffset = u32(tail.constData() + end + 16);
    if (static_cast<qint64>(directoryOffset) + directorySize > size ||
            directorySize > 16u * 1024 * 1024) {
        return entries;
    }
    pFile->seek(directoryOffset);
    const QByteArray directory = pFile->read(directorySize);
    qsizetype at = 0;
    while (at + 46 <= directory.size()) {
        const char* p = directory.constData() + at;
        if (std::memcmp(p, "PK\x01\x02", 4) != 0) {
            break;
        }
        const int nameSize = u16(p + 28);
        if (at + 46 + nameSize > directory.size()) {
            break;
        }
        // Only the ending is used, so a name in the zip can't choose where
        // the file is written.
        const QString name = QString::fromUtf8(p + 46, nameSize);
        if (!name.contains(QStringLiteral("__MACOSX"))) {
            entries.append({name.section(QLatin1Char('.'), -1).toLower(),
                    u16(p + 8),
                    u16(p + 10),
                    u32(p + 20),
                    u32(p + 24),
                    u32(p + 16),
                    u32(p + 42)});
        }
        at += 46 + nameSize + u16(p + 30) + u16(p + 32);
    }
    return entries;
}

std::optional<QByteArray> unpack(QFile* pFile, const Entry& entry) {
    if ((entry.flags & 1) != 0 || entry.size == 0 || entry.size > kMaxEntrySize ||
            entry.packedSize > kMaxEntrySize || !pFile->seek(entry.offset)) {
        return std::nullopt;
    }
    const QByteArray header = pFile->read(30);
    if (header.size() != 30 || !header.startsWith("PK\x03\x04")) {
        return std::nullopt;
    }
    pFile->seek(static_cast<qint64>(entry.offset) + 30 + u16(header.constData() + 26) +
            u16(header.constData() + 28));
    QByteArray packed = pFile->read(entry.packedSize);
    if (packed.size() != static_cast<qsizetype>(entry.packedSize)) {
        return std::nullopt;
    }
    QByteArray data;
    if (entry.method == 0) {
        data = packed;
    } else if (entry.method == 8) {
        data.resize(static_cast<qsizetype>(entry.size));
        z_stream stream{};
        if (inflateInit2(&stream, -MAX_WBITS) != Z_OK) {
            return std::nullopt;
        }
        stream.next_in = reinterpret_cast<Bytef*>(packed.data());
        stream.avail_in = static_cast<uInt>(packed.size());
        stream.next_out = reinterpret_cast<Bytef*>(data.data());
        stream.avail_out = static_cast<uInt>(data.size());
        const int result = inflate(&stream, Z_FINISH);
        const auto written = stream.total_out;
        inflateEnd(&stream);
        if (result != Z_STREAM_END || written != entry.size) {
            return std::nullopt;
        }
    } else {
        return std::nullopt;
    }
    const auto crc = crc32(0,
            reinterpret_cast<const Bytef*>(data.constData()),
            static_cast<uInt>(data.size()));
    if (crc != entry.crc) {
        return std::nullopt;
    }
    return data;
}

bool write(const QString& path, const QByteArray& data) {
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size() && file.commit();
}

QString findSibling(const QString& path, const QStringList& suffixes) {
    const QFileInfo info(path);
    const QString base = info.completeBaseName();
    // The quick way first; then ignoring upper and lower case
    for (const QString& suffix : suffixes) {
        const QString candidate = info.dir().filePath(base + QLatin1Char('.') + suffix);
        if (QFileInfo::exists(candidate)) {
            return candidate;
        }
    }
#ifdef Q_OS_WIN
    // Windows ignores upper and lower case by itself. Listing the folder for
    // every file would be slow in a folder with thousands of songs.
    return {};
#else
    QStringList filters;
    for (const QString& suffix : suffixes) {
        filters.append(QStringLiteral("*.") + suffix);
    }
    const auto files = info.dir().entryInfoList(filters, QDir::Files);
    for (const QFileInfo& file : files) {
        if (file.completeBaseName().compare(base, Qt::CaseInsensitive) == 0) {
            return file.absoluteFilePath();
        }
    }
    return {};
#endif
}

QString resolveZip(const QString& path) {
    const QFileInfo info(path);
    const QByteArray id = QCryptographicHash::hash(
            (info.absoluteFilePath() + QString::number(info.size()) +
                    QString::number(info.lastModified().toMSecsSinceEpoch()))
                    .toUtf8(),
            QCryptographicHash::Sha1)
                                  .toHex()
                                  .left(12);
    const QDir folder(QDir(CmdlineArgs::Instance().getSettingsPath())
                    .filePath(QStringLiteral("karaoke/") + QString::fromLatin1(id)));
    const QString base = folder.filePath(info.completeBaseName());
    if (QFileInfo::exists(base + QStringLiteral(".cdg"))) {
        const QString audio = findSibling(base + QStringLiteral(".cdg"), kAudioSuffixes);
        if (!audio.isEmpty()) {
            return audio;
        }
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    std::optional<Entry> audio;
    std::optional<Entry> cdg;
    const auto entries = readEntries(&file);
    for (const Entry& entry : entries) {
        if (!cdg && entry.suffix == QStringLiteral("cdg")) {
            cdg = entry;
        } else if (!audio && kAudioSuffixes.contains(entry.suffix)) {
            audio = entry;
        }
    }
    if (!audio || !cdg) {
        return {};
    }
    const auto audioData = unpack(&file, *audio);
    const auto cdgData = unpack(&file, *cdg);
    const QString audioPath = base + QLatin1Char('.') + audio->suffix;
    if (!audioData || !cdgData || !folder.mkpath(QStringLiteral(".")) ||
            !write(audioPath, *audioData) ||
            !write(base + QStringLiteral(".cdg"), *cdgData)) {
        kLogger.warning() << "Could not unpack" << path;
        return {};
    }
    return audioPath;
}

} // namespace

bool isKaraokeContainer(const QString& path) {
    return path.endsWith(QStringLiteral(".zip"), Qt::CaseInsensitive) ||
            path.endsWith(QStringLiteral(".cdg"), Qt::CaseInsensitive);
}

QString resolveKaraoke(const QString& path) {
    if (path.endsWith(QStringLiteral(".cdg"), Qt::CaseInsensitive)) {
        return findSibling(path, kAudioSuffixes);
    }
    if (path.endsWith(QStringLiteral(".zip"), Qt::CaseInsensitive)) {
        return resolveZip(path);
    }
    return path;
}

QString findCdg(const QString& audioPath) {
    return audioPath.isEmpty() ? QString() : findSibling(audioPath, {QStringLiteral("cdg")});
}

bool isVideoFile(const QString& path) {
    static const QStringList kSuffixes = {
            QStringLiteral("mp4"),
            QStringLiteral("m4v"),
    };
    return kSuffixes.contains(QFileInfo(path).suffix().toLower());
}

} // namespace candilix
