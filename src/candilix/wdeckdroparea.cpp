#include "candilix/wdeckdroparea.h"

#include <QDragEnterEvent>
#include <QDropEvent>

#include "moc_wdeckdroparea.cpp"
#include "util/dnd.h"

WDeckDropArea::WDeckDropArea(
        QWidget* pParent, UserSettingsPointer pConfig, const QString& group)
        : WWidgetGroup(pParent),
          m_pConfig(pConfig),
          m_group(group) {
    setAcceptDrops(true);
}

void WDeckDropArea::dragEnterEvent(QDragEnterEvent* pEvent) {
    DragAndDropHelper::handleTrackDragEnterEvent(pEvent, m_group, m_pConfig);
}

void WDeckDropArea::dropEvent(QDropEvent* pEvent) {
    DragAndDropHelper::handleTrackDropEvent(pEvent, *this, m_group, m_pConfig);
}
