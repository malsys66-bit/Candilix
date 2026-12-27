#pragma once

#include <QString>

namespace candilix {

/// True for files that are not music by themselves but lead to it: a karaoke
/// .zip or the .cdg half of an MP3+G pair.
bool isKaraokeContainer(const QString& path);

/// Turns a karaoke .zip or .cdg into the path of its audio file. Zips are
/// unpacked into the settings folder once. Other paths come back unchanged; an
/// empty string means that the file holds no usable karaoke track.
QString resolveKaraoke(const QString& path);

/// The .cdg file that belongs to an audio file, or an empty string.
QString findCdg(const QString& audioPath);

/// True if the file may have moving pictures.
bool isVideoFile(const QString& path);

} // namespace candilix
