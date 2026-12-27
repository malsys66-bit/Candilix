#pragma once

#include <QToolButton>
#include <QWidget>

#include "widget/wbasewidget.h"

/// The video screen in the middle of the main window.
class WVideoScreen : public QWidget, public WBaseWidget {
    Q_OBJECT
  public:
    explicit WVideoScreen(QWidget* pParent);

  protected:
    void paintEvent(QPaintEvent* pEvent) override;
    void mouseDoubleClickEvent(QMouseEvent* pEvent) override;
};

/// Chooses the display for the video output.
class WVideoDisplayMenu : public QToolButton, public WBaseWidget {
    Q_OBJECT
  public:
    explicit WVideoDisplayMenu(QWidget* pParent);

  private slots:
    void slotFillMenu();
    void slotUpdateText();
};
