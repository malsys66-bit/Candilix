#pragma once

#include <QWidget>

class QScreen;

namespace candilix {

class VideoEngine;

/// The picture for the audience: full screen on the second display, or an
/// ordinary window while only one display is connected.
class VideoOutputWindow : public QWidget {
    Q_OBJECT
  public:
    explicit VideoOutputWindow(VideoEngine* pEngine);
    void showOn(QScreen* pScreen);

  protected:
    void paintEvent(QPaintEvent* pEvent) override;
    void keyPressEvent(QKeyEvent* pEvent) override;
    void mouseDoubleClickEvent(QMouseEvent* pEvent) override;
    void closeEvent(QCloseEvent* pEvent) override;

  private:
    VideoEngine* const m_pEngine;
};

} // namespace candilix
