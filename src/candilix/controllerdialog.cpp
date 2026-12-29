#include "candilix/controllerdialog.h"

#include <QDesktopServices>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

#include "moc_controllerdialog.cpp"

ControllerDialog::ControllerDialog(QWidget* pParent,
        const QStringList& connectedLines,
        const QList<candilix::KnownController>& known)
        : QDialog(pParent),
          m_pList(new QListWidget(this)),
          m_pDriver(new QPushButton(this)) {
    setWindowTitle(tr("DJ Controllers"));
    setAttribute(Qt::WA_DeleteOnClose);
    resize(560, 620);

    auto* pLayout = new QVBoxLayout(this);
    auto* pConnected = new QLabel(connectedLines.isEmpty()
                    ? tr("No controller is connected. Connect one, then restart Candilix DJ.")
                    : connectedLines.join(QLatin1Char('\n')),
            this);
    pConnected->setTextFormat(Qt::PlainText);
    pConnected->setWordWrap(true);
    auto* pConnectedTitle = new QLabel(tr("<b>Connected now</b>"), this);
    pLayout->addWidget(pConnectedTitle);
    pLayout->addWidget(pConnected);
    pLayout->addSpacing(8);

    pLayout->addWidget(new QLabel(
            tr("<b>Controllers with a ready-made layout (%1)</b>").arg(known.size()), this));
    auto* pSearch = new QLineEdit(this);
    pSearch->setPlaceholderText(tr("Find your controller"));
    pSearch->setClearButtonEnabled(true);
    pLayout->addWidget(pSearch);
    for (const auto& controller : known) {
        m_pList->addItem(controller.name);
    }
    pLayout->addWidget(m_pList, 1);

    auto* pHelp = new QLabel(
            tr("Most controllers work as soon as they are plugged in. If Windows does not find "
               "yours, or you want to use its own sound outputs, install the driver from its "
               "maker."),
            this);
    pHelp->setWordWrap(true);
    pLayout->addWidget(pHelp);

    auto* pButtons = new QHBoxLayout();
    m_pDriver->setText(tr("Driver from the maker"));
    m_pDriver->setEnabled(false);
    pButtons->addWidget(m_pDriver);
    auto* pSettings = new QPushButton(tr("Controller settings"), this);
    pButtons->addWidget(pSettings);
    pButtons->addStretch(1);
    auto* pClose = new QPushButton(tr("Close"), this);
    pClose->setDefault(true);
    pButtons->addWidget(pClose);
    pLayout->addLayout(pButtons);

    connect(pSearch, &QLineEdit::textChanged, this, &ControllerDialog::slotFilter);
    connect(m_pList, &QListWidget::itemSelectionChanged, this, &ControllerDialog::slotSelected);
    connect(m_pDriver, &QPushButton::clicked, this, [this] {
        QDesktopServices::openUrl(QUrl(m_page));
    });
    connect(pSettings, &QPushButton::clicked, this, [this] {
        emit openSettings();
        close();
    });
    connect(pClose, &QPushButton::clicked, this, &QDialog::close);
    pSearch->setFocus();
}

void ControllerDialog::slotFilter(const QString& text) {
    const QStringList words = text.simplified().split(QLatin1Char(' '), Qt::SkipEmptyParts);
    for (int i = 0; i < m_pList->count(); ++i) {
        QString name = m_pList->item(i)->text();
        const QString joined = QString(name).remove(QLatin1Char('-')).remove(QLatin1Char(' '));
        bool matches = true;
        for (const QString& word : words) {
            matches = matches &&
                    (name.contains(word, Qt::CaseInsensitive) ||
                            joined.contains(QString(word).remove(QLatin1Char('-')),
                                    Qt::CaseInsensitive));
        }
        m_pList->item(i)->setHidden(!matches);
    }
}

void ControllerDialog::slotSelected() {
    const auto items = m_pList->selectedItems();
    m_page = items.isEmpty() ? QString() : candilix::driverPage(items.first()->text());
    m_pDriver->setEnabled(!m_page.isEmpty());
    m_pDriver->setToolTip(m_page);
}
