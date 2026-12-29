#pragma once

#include <QDialog>
#include <QStringList>

#include "candilix/controllermatch.h"

class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

/// Options > DJ Controllers: what is connected, every controller that has a
/// layout, and where the maker keeps the driver.
class ControllerDialog : public QDialog {
    Q_OBJECT
  public:
    ControllerDialog(QWidget* pParent,
            const QStringList& connectedLines,
            const QList<candilix::KnownController>& known);

  signals:
    void openSettings();

  private slots:
    void slotFilter(const QString& text);
    void slotSelected();

  private:
    QListWidget* m_pList;
    QPushButton* m_pDriver;
    QString m_page;
};
