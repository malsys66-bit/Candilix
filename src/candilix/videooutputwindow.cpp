#include "candilix/videooutputwindow.h"

#include <QWindow>
#include <QCloseEvent>
#include <QIcon>
#include <QKeyEvent>
#include <QPainter>
#include <QScreen>

#include "candilix/videoengine.h"
#include "defs_urls.h"
#include "moc_videooutputwindow.cpp"

namespace candilix {

VideoOutputWindow::VideoOutputWindow(VideoEngine* pEngine)
        : QWidget(nullptr, Qt::Window),
          m_pEngine(pEngine) {
    setWindowTitle(tr("Candilix DJ Video"));
    setWindowIcon(QIcon(QStringLiteral(MIXXX_ICON_PATH)));
    setAttribute(Qt::WA_OpaquePaintEvent);
    // Shortcuts must keep going to the decks
    setAttribute(Qt::WA_ShowWithoutActivating);
    // Must not keep the program running after the main window was closed
    setAttribute(Qt::WA_QuitOnClose, false);
    connect(pEngine, &VideoEngine::updated, this, qOverload<>(&QWidget::update));
}

void VideoOutputWindow::showOn(QScreen* pScreen) {
    hide();
    if (pScreen) {
        setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
        setCursor(Qt::BlankCursor);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        setScreen(pScreen);
#else
        winId(); // makes the window handle
        windowHandle()->setScreen(pScreen);
#endif
        setGeometry(pScreen->geometry());
        showFullScreen();
    } else {
        setWindowFlags(Qt::Window);
        unsetCursor();
        setWindowState(Qt::WindowNoState);
        resize(960, 540);
        showNormal();
    }
}

void VideoOutputWindow::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    m_pEngine->paint(&painter, rect(), false);
}

void VideoOutputWindow::keyPressEvent(QKeyEvent* pEvent) {
    if (pEvent->key() == Qt::Key_Escape) {
        m_pEngine->setOutputEnabled(false);
        return;
    }
    QWidget::keyPressEvent(pEvent);
}

void VideoOutputWindow::mouseDoubleClickEvent(QMouseEvent*) {
    m_pEngine->setOutputEnabled(false);
}

void VideoOutputWindow::closeEvent(QCloseEvent* pEvent) {
    pEvent->ignore();
    // Not from inside this event, because it hides this window
    QMetaObject::invokeMethod(
            m_pEngine, [this] { m_pEngine->setOutputEnabled(false); }, Qt::QueuedConnection);
}

} // namespace candilix
