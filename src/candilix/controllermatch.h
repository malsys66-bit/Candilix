#pragma once

#include <QList>
#include <QString>

namespace candilix {

/// A controller Candilix DJ has a layout for
struct KnownController {
    QString name; // "Pioneer DDJ-400"
    QString path; // its layout file
};

/// Which of the known controllers a connected MIDI device is, by its name.
/// Windows adds words such as "MIDI 1" or "2- " to the name of the device.
/// Returns -1 unless the model fits exactly: a DDJ-SB2 is not a DDJ-SB.
int findController(const QString& deviceName, const QList<KnownController>& known);

/// Reads the names of all layouts in a folder
QList<KnownController> knownControllers(const QString& folder);

/// The maker's page with drivers, or an empty text
QString driverPage(const QString& controllerName);

} // namespace candilix
