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

/// A button with a menu under the video screen
class WVideoMenu : public QToolButton, public WBaseWidget {
    Q_OBJECT
  public:
    explicit WVideoMenu(QWidget* pParent);
};

/// Chooses the display for the video output.
class WVideoDisplayMenu : public WVideoMenu {
    Q_OBJECT
  public:
    explicit WVideoDisplayMenu(QWidget* pParent);

  private slots:
    void slotFillMenu();
    void slotUpdateText();
};

/// Chooses how one video changes to the next, and what songs without video show.
class WVideoEffectsMenu : public WVideoMenu {
    Q_OBJECT
  public:
    explicit WVideoEffectsMenu(QWidget* pParent);

  private slots:
    void slotFillMenu();
};

/// Shows a text to the audience.
class WVideoMessageMenu : public WVideoMenu {
    Q_OBJECT
  public:
    explicit WVideoMessageMenu(QWidget* pParent);

  private slots:
    void slotFillMenu();
    void slotUpdate();
};
