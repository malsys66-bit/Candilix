#pragma once

#include "candilix/wvideoscreen.h"
#include "preferences/usersettings.h"

/// The SKINS button at the top: changes the look of the program at once.
/// The music keeps playing.
class WSkinMenu : public WVideoMenu {
    Q_OBJECT
  public:
    WSkinMenu(QWidget* pParent, UserSettingsPointer pConfig, const QStringList& skins);

  private:
    void choose(const QString& skin);

    const UserSettingsPointer m_pConfig;
};
