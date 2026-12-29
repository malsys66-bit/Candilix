#include "candilix/controllermatch.h"

#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QSet>
#include <QXmlStreamReader>
#include <algorithm>

namespace candilix {

namespace {

/// Words that say nothing about the model
const QSet<QString>& fillers() {
    static const QSet<QString> words = {
            QStringLiteral("midi"),
            QStringLiteral("usb"),
            QStringLiteral("port"),
            QStringLiteral("audio"),
            QStringLiteral("device"),
            QStringLiteral("controller"),
            QStringLiteral("in"),
            QStringLiteral("out"),
            QStringLiteral("dj"),
            QStringLiteral("pioneer"),
            QStringLiteral("pioneerdj"),
            QStringLiteral("alphatheta"),
            QStringLiteral("hercules"),
            QStringLiteral("numark"),
            QStringLiteral("reloop"),
            QStringLiteral("denon"),
            QStringLiteral("roland"),
            QStringLiteral("akai"),
            QStringLiteral("novation"),
            QStringLiteral("korg"),
            QStringLiteral("behringer"),
            QStringLiteral("vestax"),
            QStringLiteral("stanton"),
            QStringLiteral("gemini"),
            QStringLiteral("american"),
            QStringLiteral("native"),
            QStringLiteral("instruments"),
    };
    return words;
}

QStringList wordsOf(const QString& text) {
    static const QRegularExpression notWord(QStringLiteral("[^a-z0-9]+"));
    return text.toLower().split(notWord, Qt::SkipEmptyParts);
}

/// The model as one word: "Pioneer DDJ-400" is "ddj400"
QString modelOf(const QString& name) {
    QString model;
    for (const QString& word : wordsOf(name)) {
        if (!fillers().contains(word)) {
            model += word;
        }
    }
    return model;
}

bool isPortNumber(const QString& word) {
    bool isNumber = false;
    const int number = word.toInt(&isNumber);
    return isNumber && number < 17;
}

/// The device name without what Windows adds in front and behind
QString modelOfDevice(const QString& deviceName) {
    QString name = deviceName;
    // "2- DDJ-400": the second time this device was seen
    static const QRegularExpression counter(QStringLiteral("^\\s*\\d+\\s*-\\s+"));
    name.remove(counter);
    QStringList words = wordsOf(name);
    // "MIDI 1": the number of the port, but "Mixtrack 2" is a model
    for (int i = static_cast<int>(words.size()) - 1; i > 0; --i) {
        if (isPortNumber(words[i]) &&
                (words[i - 1] == QLatin1String("midi") || words[i - 1] == QLatin1String("port"))) {
            words.removeAt(i);
        }
    }
    return modelOf(words.join(QLatin1Char(' ')));
}

} // namespace

int findController(const QString& deviceName, const QList<KnownController>& known) {
    const QString device = modelOfDevice(deviceName);
    // "USB MIDI Keyboard" could be any piano keyboard
    if (device.size() < 4 || device == QLatin1String("keyboard")) {
        return -1;
    }
    int found = -1;
    for (int i = 0; i < known.size(); ++i) {
        if (modelOf(known[i].name) == device) {
            if (found >= 0) {
                return -1; // two layouts for it: the DJ has to choose
            }
            found = i;
        }
    }
    return found;
}

QList<KnownController> knownControllers(const QString& folder) {
    QList<KnownController> known;
    const QDir dir(folder);
    const QStringList files = dir.entryList({QStringLiteral("*.midi.xml"),
                                                    QStringLiteral("*.hid.xml"),
                                                    QStringLiteral("*.bulk.xml")},
            QDir::Files);
    for (const QString& fileName : files) {
        QFile file(dir.absoluteFilePath(fileName));
        if (!file.open(QIODevice::ReadOnly)) {
            continue;
        }
        QXmlStreamReader xml(&file);
        QString name;
        while (!xml.atEnd()) {
            const auto token = xml.readNext();
            if (token == QXmlStreamReader::StartElement && xml.name() == QLatin1String("name")) {
                name = xml.readElementText(QXmlStreamReader::IncludeChildElements).trimmed();
                break;
            }
            if (token == QXmlStreamReader::EndElement && xml.name() == QLatin1String("info")) {
                break;
            }
        }
        if (name.isEmpty()) {
            name = fileName.section(QLatin1Char('.'), 0, 0);
        }
        known.append({name, file.fileName()});
    }
    std::sort(known.begin(), known.end(), [](const auto& a, const auto& b) {
        return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
    });
    return known;
}

QString driverPage(const QString& controllerName) {
    static const QList<std::pair<QString, QString>> pages = {
            {QStringLiteral("pioneer"), QStringLiteral("https://alphatheta.com/support/")},
            {QStringLiteral("hercules"), QStringLiteral("https://support.hercules.com/")},
            {QStringLiteral("traktor"),
                    QStringLiteral("https://www.native-instruments.com/en/support/downloads/drivers-other-files/")},
            {QStringLiteral("roland"), QStringLiteral("https://www.roland.com/global/support/")},
            {QStringLiteral("numark"), QStringLiteral("https://www.numark.com/")},
            {QStringLiteral("denon"), QStringLiteral("https://www.denondj.com/")},
            {QStringLiteral("reloop"), QStringLiteral("https://www.reloop.com/")},
            {QStringLiteral("behringer"), QStringLiteral("https://www.behringer.com/")},
            {QStringLiteral("akai"), QStringLiteral("https://www.akaipro.com/")},
            {QStringLiteral("novation"), QStringLiteral("https://novationmusic.com/")},
            {QStringLiteral("korg"), QStringLiteral("https://www.korg.com/")},
            {QStringLiteral("allen"), QStringLiteral("https://www.allen-heath.com/")},
    };
    for (const auto& [maker, page] : pages) {
        if (controllerName.contains(maker, Qt::CaseInsensitive)) {
            return page;
        }
    }
    return {};
}

} // namespace candilix
