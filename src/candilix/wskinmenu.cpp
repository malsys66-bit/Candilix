#include "candilix/wskinmenu.h"

#include <QMenu>
#include <QTimer>

#include "moc_wskinmenu.cpp"

namespace {
const ConfigKey kSchemeKey(QStringLiteral("[Config]"), QStringLiteral("Scheme"));
}

WSkinMenu::WSkinMenu(QWidget* pParent, UserSettingsPointer pConfig, const QStringList& skins)
        : WVideoMenu(pParent),
          m_pConfig(pConfig) {
    setText(tr("SKINS"));
    setToolTip(tr("Change the look of Candilix DJ. The music keeps playing."));
    const QString configured = m_pConfig->getValueString(kSchemeKey);
    const QString current = skins.contains(configured) ? configured : skins.value(0);
    for (const QString& skin : skins) {
        QAction* pAction = menu()->addAction(skin);
        pAction->setCheckable(true);
        pAction->setChecked(skin == current);
        connect(pAction, &QAction::triggered, this, [this, skin, current] {
            if (skin != current) {
                choose(skin);
            }
        });
    }
}

void WSkinMenu::choose(const QString& skin) {
    m_pConfig->setValue(kSchemeKey, skin);
    // Changing the look deletes this button, so the menu has to close first
    QWidget* pWindow = window();
    QTimer::singleShot(100, pWindow, [pWindow] {
        QMetaObject::invokeMethod(pWindow, "rebootMixxxView");
    });
}
