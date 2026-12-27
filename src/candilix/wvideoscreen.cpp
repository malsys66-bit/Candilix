#include "candilix/wvideoscreen.h"

#include <QGuiApplication>
#include <QMenu>
#include <QPainter>
#include <QScreen>

#include "candilix/videoengine.h"
#include "moc_wvideoscreen.cpp"

using candilix::VideoEngine;

namespace {
QString describe(const QScreen* pScreen) {
    const int number = static_cast<int>(QGuiApplication::screens().indexOf(pScreen)) + 1;
    const QSize size = pScreen->size() * pScreen->devicePixelRatio();
    return QObject::tr("Display %1 (%2 x %3)").arg(number).arg(size.width()).arg(size.height());
}
} // namespace

WVideoScreen::WVideoScreen(QWidget* pParent)
        : QWidget(pParent),
          WBaseWidget(this) {
    setAttribute(Qt::WA_OpaquePaintEvent);
    setMinimumSize(160, 90);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    if (auto* pEngine = VideoEngine::instance()) {
        connect(pEngine, &VideoEngine::updated, this, qOverload<>(&QWidget::update));
    }
    setToolTip(tr("Video and karaoke screen. Follows the volume and crossfader.\n"
                  "Double-click to turn the second display on or off."));
}

void WVideoScreen::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    if (const auto* pEngine = VideoEngine::instance()) {
        pEngine->paint(&painter, rect(), true);
    }
}

void WVideoScreen::mouseDoubleClickEvent(QMouseEvent*) {
    if (auto* pEngine = VideoEngine::instance()) {
        pEngine->setOutputEnabled(!pEngine->outputEnabled());
    }
}

WVideoDisplayMenu::WVideoDisplayMenu(QWidget* pParent)
        : QToolButton(pParent),
          WBaseWidget(this) {
    setPopupMode(QToolButton::InstantPopup);
    setFocusPolicy(Qt::NoFocus);
    setToolButtonStyle(Qt::ToolButtonTextOnly);
    auto* pMenu = new QMenu(this);
    setMenu(pMenu);
    connect(pMenu, &QMenu::aboutToShow, this, &WVideoDisplayMenu::slotFillMenu);
    connect(qGuiApp, &QGuiApplication::screenAdded, this, &WVideoDisplayMenu::slotUpdateText);
    connect(qGuiApp,
            &QGuiApplication::screenRemoved,
            this,
            &WVideoDisplayMenu::slotUpdateText,
            Qt::QueuedConnection);
    if (auto* pEngine = VideoEngine::instance()) {
        connect(pEngine, &VideoEngine::outputChanged, this, &WVideoDisplayMenu::slotUpdateText);
    }
    slotUpdateText();
}

void WVideoDisplayMenu::slotUpdateText() {
    const auto* pEngine = VideoEngine::instance();
    const QScreen* pScreen = pEngine ? pEngine->outputScreen() : nullptr;
    setText(pScreen ? describe(pScreen) : tr("One display"));
}

void WVideoDisplayMenu::slotFillMenu() {
    QMenu* pMenu = menu();
    pMenu->clear();
    auto* pEngine = VideoEngine::instance();
    if (!pEngine) {
        return;
    }
    const QScreen* pMainScreen = window()->screen();
    const auto screens = QGuiApplication::screens();
    for (QScreen* pScreen : screens) {
        const bool isMain = pScreen == pMainScreen;
        QAction* pAction = pMenu->addAction(
                isMain ? tr("%1, in use by Candilix DJ").arg(describe(pScreen)) : describe(pScreen));
        pAction->setCheckable(true);
        pAction->setEnabled(!isMain);
        pAction->setChecked(pScreen == pEngine->outputScreen());
        connect(pAction, &QAction::triggered, pEngine, [pEngine, pScreen] {
            // The display may have been unplugged while the menu was open
            if (QGuiApplication::screens().contains(pScreen)) {
                pEngine->chooseScreen(pScreen);
            }
        });
    }
    pMenu->addSeparator();
#ifdef __WINDOWS__
    pMenu->addAction(tr("Extend the Windows desktop to a second display"),
            pEngine,
            &VideoEngine::extendDesktop);
#endif
    if (screens.size() < 2) {
        pMenu->addAction(tr("Connect a second display and choose Extend (Windows+P)"))
                ->setEnabled(false);
    }
}
