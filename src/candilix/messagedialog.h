#pragma once

#include <QDialog>
#include <QTimer>

#include "candilix/messagecard.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

namespace candilix {

/// Shows the message as the audience will see it
class MessagePreview : public QWidget {
    Q_OBJECT
  public:
    explicit MessagePreview(QWidget* pParent);
    void setMessage(const Message& message);

  protected:
    void paintEvent(QPaintEvent* pEvent) override;

  private:
    Message m_message;
    MessageCard m_card;
    QTimer m_timer;
    double m_seconds = 0;
};

/// Here the texts for the audience are written. Changes count at once.
class MessageDialog : public QDialog {
    Q_OBJECT
  public:
    static void open(QWidget* pParent);
    ~MessageDialog() override;

  private slots:
    void slotSelected(int row);
    void slotEdited();
    void slotAdd();
    void slotDelete();
    void slotShow(bool on);
    void slotOccasion();
    void slotPicture();

  private:
    explicit MessageDialog(QWidget* pParent);
    void updateRow(int row);
    void save();
    void updateShowButton();

    QList<Message> m_messages;
    QListWidget* m_pList;
    QComboBox* m_pOccasion;
    QLineEdit* m_pHeadline;
    QLineEdit* m_pLine;
    QPushButton* m_pPicture;
    QCheckBox* m_pBetween;
    MessagePreview* m_pPreview;
    QPushButton* m_pShow;
    QPushButton* m_pDelete;
    QTimer m_saveTimer;
    bool m_filling = false;
};

} // namespace candilix
