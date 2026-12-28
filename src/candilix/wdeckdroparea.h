#pragma once

#include "preferences/usersettings.h"
#include "widget/trackdroptarget.h"
#include "widget/wwidgetgroup.h"

/// A widget group around a whole deck. A song may be dropped anywhere on it,
/// also on the buttons and the gaps between them.
class WDeckDropArea : public WWidgetGroup, public TrackDropTarget {
    Q_OBJECT
  public:
    WDeckDropArea(QWidget* pParent, UserSettingsPointer pConfig, const QString& group);

  signals:
    void trackDropped(const QString& fileName, const QString& group) override;
    void cloneDeck(const QString& sourceGroup, const QString& targetGroup) override;

  protected:
    void dragEnterEvent(QDragEnterEvent* pEvent) override;
    void dropEvent(QDropEvent* pEvent) override;

  private:
    const UserSettingsPointer m_pConfig;
    const QString m_group;
};
