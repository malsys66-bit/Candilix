#include "candilix/messagedialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QImageReader>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QPointer>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QVBoxLayout>

#include "candilix/videoengine.h"
#include "moc_messagedialog.cpp"

namespace candilix {

namespace {
constexpr int kMaxMessages = 30;
} // namespace

MessagePreview::MessagePreview(QWidget* pParent)
        : QWidget(pParent) {
    setFixedSize(480, 270);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        m_seconds += m_timer.interval() / 1000.0;
        update();
    });
    m_timer.start(40);
}

void MessagePreview::setMessage(const Message& message) {
    m_message = message;
    update();
}

void MessagePreview::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    m_card.draw(&painter, rect(), m_message, m_seconds);
}

void MessageDialog::open(QWidget* pParent) {
    static QPointer<MessageDialog> s_pDialog;
    if (!s_pDialog) {
        s_pDialog = new MessageDialog(pParent);
    }
    s_pDialog->show();
    s_pDialog->raise();
    s_pDialog->activateWindow();
}

MessageDialog::MessageDialog(QWidget* pParent)
        : QDialog(pParent),
          m_pList(new QListWidget(this)),
          m_pOccasion(new QComboBox(this)),
          m_pHeadline(new QLineEdit(this)),
          m_pLine(new QLineEdit(this)),
          m_pPicture(new QPushButton(tr("Choose a picture..."), this)),
          m_pBetween(new QCheckBox(tr("Also show it between songs in Automix"), this)),
          m_pPreview(new MessagePreview(this)),
          m_pShow(new QPushButton(this)),
          m_pDelete(new QPushButton(tr("Delete"), this)) {
    setAttribute(Qt::WA_DeleteOnClose);
    setObjectName(QStringLiteral("MessageDialog"));
    setWindowTitle(tr("Messages for the audience"));
    setStyleSheet(QStringLiteral(
            "#MessageDialog { background-color: #17181d; }"
            "#MessageDialog QLabel, #MessageDialog QCheckBox { color: #d9d6d0; }"
            "#MessageDialog QLineEdit, #MessageDialog QListWidget, #MessageDialog QComboBox {"
            " background-color: #101116; color: #f2efe9; border: 1px solid #2d303e; padding: 4px; }"
            "#MessageDialog QComboBox QAbstractItemView {"
            " background-color: #101116; color: #f2efe9; selection-background-color: #ff8c24;"
            " selection-color: #17181d; }"
            "#MessageDialog QListWidget::item { padding: 5px; }"
            "#MessageDialog QListWidget::item:selected { background-color: #30404c; color: #f2efe9; }"
            "#MessageDialog QPushButton { background-color: #1c1e27; color: #d9d6d0;"
            " border: 1px solid #2d303e; border-radius: 2px; padding: 6px 12px; font-weight: bold; }"
            "#MessageDialog QPushButton:hover { border: 1px solid #ff8c24; }"
            "#MessageDialog QPushButton:checked { background-color: #ff8c24; color: #17181d; }"
            "#MessageDialog QPushButton:disabled { color: #6f717f; }"));

    auto* pAdd = new QPushButton(tr("New message"), this);
    auto* pClose = new QPushButton(tr("Close"), this);
    // Return in a text field must not press anything
    for (QPushButton* pButton : {pAdd, m_pDelete, m_pPicture, m_pShow, pClose}) {
        pButton->setAutoDefault(false);
    }
    m_pShow->setCheckable(true);
    m_pList->setFixedWidth(210);
    for (int i = 0; i <= static_cast<int>(Occasion::Last); ++i) {
        m_pOccasion->addItem(occasionName(static_cast<Occasion>(i)));
    }
    m_pHeadline->setMaxLength(120);
    m_pLine->setMaxLength(200);

    auto* pLeft = new QVBoxLayout();
    pLeft->addWidget(m_pList, 1);
    auto* pLeftButtons = new QHBoxLayout();
    pLeftButtons->addWidget(pAdd);
    pLeftButtons->addWidget(m_pDelete);
    pLeft->addLayout(pLeftButtons);
    auto* pForm = new QFormLayout();
    pForm->addRow(tr("Background"), m_pOccasion);
    pForm->addRow(QString(), m_pPicture);
    pForm->addRow(tr("Large text"), m_pHeadline);
    pForm->addRow(tr("Small text"), m_pLine);
    pForm->addRow(QString(), m_pBetween);
    auto* pRight = new QVBoxLayout();
    pRight->addWidget(m_pPreview);
    pRight->addLayout(pForm);
    pRight->addStretch(1);
    auto* pButtons = new QHBoxLayout();
    pButtons->addWidget(m_pShow, 1);
    pButtons->addWidget(pClose);
    pRight->addLayout(pButtons);
    auto* pLayout = new QHBoxLayout(this);
    pLayout->addLayout(pLeft);
    pLayout->addLayout(pRight);

    if (const auto* pEngine = VideoEngine::instance()) {
        m_messages = pEngine->messages();
    }
    for (int i = 0; i < m_messages.size(); ++i) {
        m_pList->addItem(QString());
        updateRow(i);
    }
    m_saveTimer.setSingleShot(true);
    connect(&m_saveTimer, &QTimer::timeout, this, &MessageDialog::save);
    connect(m_pList, &QListWidget::currentRowChanged, this, &MessageDialog::slotSelected);
    connect(m_pOccasion, qOverload<int>(&QComboBox::activated), this, &MessageDialog::slotOccasion);
    connect(m_pHeadline, &QLineEdit::textEdited, this, &MessageDialog::slotEdited);
    connect(m_pLine, &QLineEdit::textEdited, this, &MessageDialog::slotEdited);
    connect(m_pBetween, &QCheckBox::toggled, this, &MessageDialog::slotEdited);
    connect(m_pPicture, &QPushButton::clicked, this, &MessageDialog::slotPicture);
    connect(pAdd, &QPushButton::clicked, this, &MessageDialog::slotAdd);
    connect(m_pDelete, &QPushButton::clicked, this, &MessageDialog::slotDelete);
    connect(m_pShow, &QPushButton::clicked, this, &MessageDialog::slotShow);
    connect(pClose, &QPushButton::clicked, this, &QDialog::close);
    if (auto* pEngine = VideoEngine::instance()) {
        connect(pEngine, &VideoEngine::messagesChanged, this, &MessageDialog::updateShowButton);
    }
    if (m_messages.isEmpty()) {
        slotAdd();
    } else {
        m_pList->setCurrentRow(0);
    }
}

MessageDialog::~MessageDialog() {
    if (m_saveTimer.isActive()) {
        save();
    }
}

void MessageDialog::updateRow(int row) {
    const Message& message = m_messages.at(row);
    const QString text = message.headline.isEmpty() ? message.line : message.headline;
    m_pList->item(row)->setText(text.isEmpty() ? tr("(no text)") : text);
    m_pList->item(row)->setToolTip(occasionName(message.occasion));
}

void MessageDialog::slotSelected(int row) {
    const bool valid = row >= 0 && row < m_messages.size();
    for (QWidget* pWidget : QList<QWidget*>{m_pOccasion, m_pHeadline, m_pLine, m_pBetween, m_pShow, m_pDelete}) {
        pWidget->setEnabled(valid);
    }
    if (valid) {
        m_filling = true;
        const Message& message = m_messages.at(row);
        m_pOccasion->setCurrentIndex(static_cast<int>(message.occasion));
        m_pHeadline->setText(message.headline);
        m_pLine->setText(message.line);
        m_pBetween->setChecked(message.betweenSongs);
        m_pPicture->setVisible(message.occasion == Occasion::Picture);
        m_pPreview->setMessage(message);
        m_filling = false;
    }
    updateShowButton();
}

void MessageDialog::slotEdited() {
    const int row = m_pList->currentRow();
    if (m_filling || row < 0 || row >= m_messages.size()) {
        return;
    }
    Message& message = m_messages[row];
    message.occasion = static_cast<Occasion>(m_pOccasion->currentIndex());
    message.headline = m_pHeadline->text();
    message.line = m_pLine->text();
    message.betweenSongs = m_pBetween->isChecked();
    updateRow(row);
    m_pPreview->setMessage(message);
    m_saveTimer.start(300);
}

void MessageDialog::slotOccasion() {
    const int row = m_pList->currentRow();
    if (row < 0) {
        return;
    }
    // Change the text only if it is still the one to start with
    const Occasion before = m_messages.at(row).occasion;
    const auto occasion = static_cast<Occasion>(m_pOccasion->currentIndex());
    if (m_pHeadline->text().isEmpty() || m_pHeadline->text() == occasionText(before)) {
        m_pHeadline->setText(occasionText(occasion));
    }
    m_pPicture->setVisible(occasion == Occasion::Picture);
    slotEdited();
    if (occasion == Occasion::Picture && m_messages.at(row).picture.isEmpty()) {
        slotPicture();
    }
}

void MessageDialog::slotPicture() {
    const int row = m_pList->currentRow();
    if (row < 0) {
        return;
    }
    QStringList patterns;
    const auto formats = QImageReader::supportedImageFormats();
    for (const QByteArray& format : formats) {
        patterns.append(QStringLiteral("*.") + QString::fromLatin1(format));
    }
    const QString path = QFileDialog::getOpenFileName(this,
            tr("Choose a picture"),
            QStandardPaths::writableLocation(QStandardPaths::PicturesLocation),
            tr("Pictures (%1)").arg(patterns.join(QLatin1Char(' '))));
    if (!path.isEmpty() && row < m_messages.size()) {
        m_messages[row].picture = path;
        slotEdited();
    }
}

void MessageDialog::slotAdd() {
    if (m_messages.size() >= kMaxMessages) {
        return;
    }
    Message message;
    message.headline = occasionText(message.occasion);
    m_messages.append(message);
    m_pList->addItem(QString());
    updateRow(static_cast<int>(m_messages.size()) - 1);
    m_pList->setCurrentRow(static_cast<int>(m_messages.size()) - 1);
    m_pHeadline->setFocus();
    m_pHeadline->selectAll();
    save();
}

void MessageDialog::slotDelete() {
    const int row = m_pList->currentRow();
    if (row < 0) {
        return;
    }
    if (auto* pEngine = VideoEngine::instance()) {
        pEngine->showMessage(-1); // the numbers change
    }
    m_messages.removeAt(row);
    {
        const QSignalBlocker blocker(m_pList);
        delete m_pList->takeItem(row);
    }
    save();
    slotSelected(m_pList->currentRow());
}

void MessageDialog::slotShow(bool on) {
    save();
    if (auto* pEngine = VideoEngine::instance()) {
        pEngine->showMessage(on ? m_pList->currentRow() : -1);
    }
}

void MessageDialog::save() {
    m_saveTimer.stop();
    if (auto* pEngine = VideoEngine::instance()) {
        pEngine->setMessages(m_messages);
    }
}

void MessageDialog::updateShowButton() {
    const auto* pEngine = VideoEngine::instance();
    const bool on = pEngine && pEngine->shownMessage() >= 0 &&
            pEngine->shownMessage() == m_pList->currentRow();
    m_pShow->setChecked(on);
    m_pShow->setText(on ? tr("TAKE IT OFF THE SCREEN") : tr("SHOW IT NOW"));
}

} // namespace candilix
