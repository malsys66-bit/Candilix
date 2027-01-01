#pragma once

#include <QList>
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QTimer>

#include "preferences/usersettings.h"

class QMessageBox;
class QNetworkAccessManager;
class QWidget;

namespace candilix {

/// What was fixed or added in one version
struct UpdateNotes {
    QString version;
    QStringList fixes;
};

struct UpdateAnswer {
    bool ok = false;
    /// The newest version, and in a line what changed (may be empty)
    QString version;
    QString what;
    /// Every version the list knows, newest first
    QList<UpdateNotes> history;
};

/// Reads what the list of versions says about Candilix DJ. Anything that isn't
/// a plain version number is refused.
UpdateAnswer readUpdateList(const QByteArray& text);
bool isNewerVersion(const QString& version, const QString& mine);
/// The fixes of every version newer than mine, as far as the newest one; if mine
/// is the newest, its own fixes. Empty if the list has none.
QString listOfFixes(const UpdateAnswer& answer, const QString& mine);

/// Tells people when there is a newer Candilix DJ on candilix.co.uk. It reads
/// one small public list, at most once a day, and sends nothing about them or
/// their music. It never downloads or installs anything by itself.
///
/// It only speaks up before the first song is played: once music has been
/// playing, the message waits for the next start. Nobody wants it at a gig.
class UpdateCheck : public QObject {
    Q_OBJECT
  public:
    UpdateCheck(UserSettingsPointer pConfig, QWidget* pWindow);

    /// A few seconds after the start, if it is switched on and due
    void start();
    /// Help > Check for Updates
    void checkNow();

  private:
    void check();
    void answered(const UpdateAnswer& answer);
    void tick();
    void offer();
    void tell(const QString& text);

    UserSettingsPointer m_pConfig;
    QPointer<QWidget> m_pWindow;
    QNetworkAccessManager* m_pNetwork;
    QTimer m_timer;
    UpdateAnswer m_found;
    QPointer<QMessageBox> m_pBox;
    bool m_asked;
    bool m_busy;
    bool m_offerDue;
};

} // namespace candilix
