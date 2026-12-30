#include "candilix/wvideoscreen.h"

#include <QGuiApplication>
#include <QMenu>
#include <QPainter>
#include <QScreen>
#include <QStyle>

#include "candilix/messagedialog.h"
#include "candilix/videoengine.h"
#include "moc_wvideoscreen.cpp"

using candilix::VideoEngine;

namespace {
QString describe(const QScreen* pScreen) {
    const int number = static_cast<int>(QGuiApplication::screens().indexOf(const_cast<QScreen*>(pScreen))) + 1;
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

WVideoMenu::WVideoMenu(QWidget* pParent)
        : QToolButton(pParent),
          WBaseWidget(this) {
    setPopupMode(QToolButton::InstantPopup);
    setFocusPolicy(Qt::NoFocus);
    setToolButtonStyle(Qt::ToolButtonTextOnly);
    setMenu(new QMenu(this));
}

WVideoEffectsMenu::WVideoEffectsMenu(QWidget* pParent)
        : WVideoMenu(pParent) {
    setText(tr("EFFECTS"));
    setToolTip(tr("How one video changes to the next, and what songs without video show"));
    connect(menu(), &QMenu::aboutToShow, this, &WVideoEffectsMenu::slotFillMenu);
}

void WVideoEffectsMenu::slotFillMenu() {
    QMenu* pMenu = menu();
    pMenu->clear();
    auto* pEngine = VideoEngine::instance();
    if (!pEngine) {
        return;
    }
    using candilix::VideoTransition;
    pMenu->addAction(tr("CHANGE FROM ONE VIDEO TO THE NEXT"))->setEnabled(false);
    QList<VideoTransition> transitions;
    for (int i = 0; i <= static_cast<int>(VideoTransition::Last); ++i) {
        transitions.append(static_cast<VideoTransition>(i));
    }
    transitions.append(VideoTransition::Random);
    for (const VideoTransition transition : std::as_const(transitions)) {
        QAction* pAction = pMenu->addAction(candilix::transitionName(transition));
        pAction->setCheckable(true);
        pAction->setChecked(transition == pEngine->transition());
        connect(pAction, &QAction::triggered, pEngine, [pEngine, transition] {
            pEngine->setTransition(transition);
        });
    }
    pMenu->addSeparator();
    pMenu->addAction(tr("SONGS WITHOUT VIDEO"))->setEnabled(false);
    QAction* pAction = pMenu->addAction(tr("Kaleidoscope and title when 2ND SCREEN is on"));
    pAction->setCheckable(true);
    pAction->setChecked(pEngine->kaleidoscopeEnabled());
    connect(pAction, &QAction::toggled, pEngine, &VideoEngine::setKaleidoscopeEnabled);
}

WVideoDisplayMenu::WVideoDisplayMenu(QWidget* pParent)
        : WVideoMenu(pParent) {
    auto* pMenu = menu();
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
    setText(pScreen ? tr("Display %1").arg(QGuiApplication::screens().indexOf(const_cast<QScreen*>(pScreen)) + 1)
                    : tr("One display"));
    setToolTip(pScreen ? describe(pScreen) : QString());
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

WVideoMessageMenu::WVideoMessageMenu(QWidget* pParent)
        : WVideoMenu(pParent) {
    setText(tr("MESSAGE"));
    setToolTip(tr("Your own text for the audience: birthdays, weddings, the venue"));
    connect(menu(), &QMenu::aboutToShow, this, &WVideoMessageMenu::slotFillMenu);
    if (auto* pEngine = VideoEngine::instance()) {
        connect(pEngine, &VideoEngine::messagesChanged, this, &WVideoMessageMenu::slotUpdate);
    }
}

void WVideoMessageMenu::slotUpdate() {
    const auto* pEngine = VideoEngine::instance();
    setProperty("on", pEngine && pEngine->shownMessage() >= 0);
    style()->unpolish(this);
    style()->polish(this);
}

void WVideoMessageMenu::slotFillMenu() {
    QMenu* pMenu = menu();
    pMenu->clear();
    auto* pEngine = VideoEngine::instance();
    if (!pEngine) {
        return;
    }
    const auto& messages = pEngine->messages();
    if (!messages.isEmpty()) {
        pMenu->addAction(tr("SHOW NOW"))->setEnabled(false);
    }
    for (int i = 0; i < messages.size(); ++i) {
        QString text = messages.at(i).headline.simplified();
        if (text.isEmpty()) {
            text = messages.at(i).line.simplified();
        }
        if (text.length() > 40) {
            text = text.left(38) + QStringLiteral("...");
        }
        QAction* pAction = pMenu->addAction(text.replace('&', QStringLiteral("&&")));
        pAction->setCheckable(true);
        pAction->setChecked(i == pEngine->shownMessage());
        // Once more takes it off again
        connect(pAction, &QAction::triggered, pEngine, [pEngine, i](bool on) {
            pEngine->showMessage(on ? i : -1);
        });
    }
    if (pEngine->shownMessage() >= 0) {
        pMenu->addAction(tr("Take the message off"), pEngine, [pEngine] {
            pEngine->showMessage(-1);
        });
    }
    if (!messages.isEmpty()) {
        pMenu->addSeparator();
    }
    pMenu->addAction(tr("Write messages..."), this, [this] {
        candilix::MessageDialog::open(window());
    });
}
