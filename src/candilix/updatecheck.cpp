#include "candilix/updatecheck.h"

#include <QApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPushButton>
#include <QRegularExpression>
#include <QVersionNumber>
#include <QWidget>

#include "defs_urls.h"
#include "mixer/playerinfo.h"
#include "moc_updatecheck.cpp"

namespace candilix {

namespace {

const QString kList = QStringLiteral(
        "https://raw.githubusercontent.com/malsys66-bit/candilix/website/public/versions.json");
// Whatever the list says, Download only ever opens this page
const QString kPage = QStringLiteral("https://candilix.co.uk/dj");
const ConfigKey kSwitch("[Candilix]", "update_check");
const ConfigKey kLast("[Candilix]", "update_last_check");
const ConfigKey kSkip("[Candilix]", "update_skipped_version");
// A little under a day, so that the same time each day counts as a new day
constexpr qint64 kPauseSeconds = 20 * 3600;
constexpr int kStartDelayMillis = 8000;
constexpr int kTimeoutMillis = 12000;
constexpr qint64 kLargestList = 65536;

} // namespace

UpdateAnswer readUpdateList(const QByteArray& text, const QString& program) {
    static const QRegularExpression kVersion(QStringLiteral("\\A[0-9]{1,5}(\\.[0-9]{1,5}){1,3}\\z"));
    UpdateAnswer answer;
    const QJsonObject entry = QJsonDocument::fromJson(text).object().value(program).toObject();
    const QString version = entry.value(QStringLiteral("version")).toString();
    if (!kVersion.match(version).hasMatch()) {
        return answer;
    }
    answer.ok = true;
    answer.version = version;
    answer.what = entry.value(QStringLiteral("new")).toString().simplified().left(200);
    return answer;
}

bool isNewerVersion(const QString& version, const QString& mine) {
    return QVersionNumber::fromString(version).normalized() >
            QVersionNumber::fromString(mine).normalized();
}

UpdateCheck::UpdateCheck(UserSettingsPointer pConfig, QWidget* pWindow)
        : QObject(pWindow),
          m_pConfig(pConfig),
          m_pWindow(pWindow),
          m_pNetwork(new QNetworkAccessManager(this)),
          m_asked(false),
          m_busy(false),
          m_offerDue(false) {
    m_timer.setInterval(1000);
    connect(&m_timer, &QTimer::timeout, this, &UpdateCheck::tick);
}

void UpdateCheck::start() {
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    const qint64 last = m_pConfig->getValueString(kLast).toLongLong();
    if (!m_pConfig->getValue(kSwitch, true) || (last <= now && now - last < kPauseSeconds)) {
        return;
    }
    QTimer::singleShot(kStartDelayMillis, this, [this] {
        if (!m_busy) {
            check();
        }
    });
}

void UpdateCheck::checkNow() {
    m_asked = true;
    if (!m_busy) {
        check();
    }
}

void UpdateCheck::check() {
    m_busy = true;
    // Another list, for tests
    const QByteArray other = qgetenv("CANDILIX_UPDATE_LIST");
    QNetworkRequest request(other.isEmpty() ? QUrl(kList) : QUrl::fromUserInput(QString::fromLocal8Bit(other)));
    request.setTransferTimeout(kTimeoutMillis);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
            QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
    request.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("CandilixDJ"));
    QNetworkReply* pReply = m_pNetwork->get(request);
    connect(pReply, &QNetworkReply::finished, this, [this, pReply] {
        pReply->deleteLater();
        m_busy = false;
        if (pReply->error() != QNetworkReply::NoError) {
            qWarning() << "Update check failed:" << pReply->errorString();
            answered(UpdateAnswer());
            return;
        }
        const QByteArray list = pReply->read(kLargestList);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
        // The normal program needs Windows 10, so the Windows 7 edition is only
        // offered versions made for Windows 7. No entry means that this is the newest.
        UpdateAnswer answer = readUpdateList(list, QStringLiteral("dj7"));
        if (!answer.ok && readUpdateList(list).ok) {
            answer.ok = true;
            answer.version = QStringLiteral(CANDILIX_VERSION);
        }
        answered(answer);
#else
        answered(readUpdateList(list));
#endif
    });
}

void UpdateCheck::answered(const UpdateAnswer& answer) {
    if (!answer.ok) {
        if (m_asked) {
            m_asked = false;
            tell(tr("Candilix DJ couldn't check for updates. Are you online?"));
        }
        return;
    }
    if (!isNewerVersion(answer.version, CANDILIX_VERSION)) {
        qInfo() << "Update check: newest version is" << answer.version;
        m_pConfig->setValue(kLast, QString::number(QDateTime::currentSecsSinceEpoch()));
        if (m_asked) {
            m_asked = false;
            tell(tr("You have the newest version, %1.").arg(CANDILIX_VERSION));
        }
        return;
    }
    qInfo() << "Update check: version" << answer.version << "is available";
    if (!m_asked && m_pConfig->getValueString(kSkip) == answer.version) {
        m_pConfig->setValue(kLast, QString::number(QDateTime::currentSecsSinceEpoch()));
        return;
    }
    m_found = answer;
    m_offerDue = true;
    m_timer.start();
    tick();
}

void UpdateCheck::tick() {
    if (!m_offerDue) {
        m_timer.stop();
        return;
    }
    if (!m_asked && PlayerInfo::instance().getCurrentPlayingDeck() >= 0) {
        // The date of the check isn't kept, so the next start asks again
        qInfo() << "Update check: music is playing, the message waits for the next start";
        m_offerDue = false;
        m_timer.stop();
        return;
    }
    if (QApplication::activeModalWidget() || QApplication::activePopupWidget()) {
        return;
    }
    m_offerDue = false;
    m_timer.stop();
    m_asked = false;
    m_pConfig->setValue(kLast, QString::number(QDateTime::currentSecsSinceEpoch()));
    offer();
}

void UpdateCheck::offer() {
    if (m_pBox) {
        m_pBox->raise();
        return;
    }
    // Not modal: the decks stay in reach while it is open
    auto* pBox = new QMessageBox(m_pWindow);
    m_pBox = pBox;
    pBox->setAttribute(Qt::WA_DeleteOnClose);
    pBox->setWindowModality(Qt::NonModal);
    pBox->setIcon(QMessageBox::Information);
    pBox->setTextFormat(Qt::PlainText);
    pBox->setWindowTitle(tr("New version"));
    pBox->setText(tr("Candilix DJ %1 is available. You have %2.").arg(m_found.version, CANDILIX_VERSION));
    QString more = tr("Download opens candilix.co.uk in your browser. "
                      "Close Candilix DJ before you install. Your songs, playlists and settings are kept.");
    if (!m_found.what.isEmpty()) {
        more = tr("What's new: %1").arg(m_found.what) + QStringLiteral("\n\n") + more;
    }
    pBox->setInformativeText(more);
    auto* pDownload = pBox->addButton(tr("Download"), QMessageBox::AcceptRole);
    auto* pSkip = pBox->addButton(tr("Skip this version"), QMessageBox::DestructiveRole);
    auto* pLater = pBox->addButton(tr("Later"), QMessageBox::RejectRole);
    pBox->setDefaultButton(pLater);
    pBox->setEscapeButton(pLater);
    connect(pDownload, &QPushButton::clicked, this, [] {
        QDesktopServices::openUrl(QUrl(kPage));
    });
    connect(pSkip, &QPushButton::clicked, this, [this, version = m_found.version] {
        m_pConfig->setValue(kSkip, version);
    });
    qInfo() << "Update check: offers version" << m_found.version;
    pBox->show();
}

void UpdateCheck::tell(const QString& text) {
    auto* pBox = new QMessageBox(QMessageBox::Information,
            tr("Check for updates"),
            text,
            QMessageBox::Ok,
            m_pWindow);
    pBox->setAttribute(Qt::WA_DeleteOnClose);
    pBox->setWindowModality(Qt::NonModal);
    pBox->show();
}

} // namespace candilix
