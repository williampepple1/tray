#include "MainWindow.h"

#include <QAbstractItemView>
#include <QCloseEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPushButton>
#include <QVBoxLayout>

namespace {

constexpr int WindowIdRole = Qt::UserRole;

QString formatEntry(const AppWindowInfo &window)
{
    if (window.processName.isEmpty()) {
        return window.title;
    }

    return QStringLiteral("%1 (%2)").arg(window.title, window.processName);
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle(QStringLiteral("Qt Tray Manager"));
    resize(560, 420);

    auto *layout = new QVBoxLayout(this);

    m_hintLabel = new QLabel(this);
    m_hintLabel->setWordWrap(true);
    layout->addWidget(m_hintLabel);

    m_list = new QListWidget(this);
    m_list->setSelectionMode(QAbstractItemView::SingleSelection);
    layout->addWidget(m_list, 1);

    auto *row = new QHBoxLayout();
    m_addButton = new QPushButton(QStringLiteral("Add open application…"), this);
    m_showButton = new QPushButton(QStringLiteral("Show"), this);
    m_restoreButton = new QPushButton(QStringLiteral("Restore to taskbar"), this);
    m_restoreAllButton = new QPushButton(QStringLiteral("Restore all"), this);
    m_quitButton = new QPushButton(QStringLiteral("Quit Tray Manager"), this);
    row->addWidget(m_addButton);
    row->addWidget(m_showButton);
    row->addWidget(m_restoreButton);
    row->addStretch(1);
    row->addWidget(m_restoreAllButton);
    row->addWidget(m_quitButton);
    layout->addLayout(row);

    connect(m_addButton, &QPushButton::clicked, this, &MainWindow::addApplicationRequested);
    connect(m_showButton, &QPushButton::clicked, this, [this] {
        const std::uintptr_t id = selectedWindowId();
        if (id != 0) {
            emit showApplicationRequested(static_cast<quintptr>(id));
        }
    });
    connect(m_restoreButton, &QPushButton::clicked, this, [this] {
        const std::uintptr_t id = selectedWindowId();
        if (id != 0) {
            emit restoreApplicationRequested(static_cast<quintptr>(id));
        }
    });
    connect(m_restoreAllButton, &QPushButton::clicked, this, &MainWindow::restoreAllRequested);
    connect(m_quitButton, &QPushButton::clicked, this, &MainWindow::quitRequested);

    connect(m_list, &QListWidget::itemSelectionChanged, this, &MainWindow::updateButtons);
    connect(m_list, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *) {
        const std::uintptr_t id = selectedWindowId();
        if (id != 0) {
            emit showApplicationRequested(static_cast<quintptr>(id));
        }
    });

    rebuildList();
    updateButtons();
}

void MainWindow::setWindowManager(WindowManager *windowManager)
{
    m_windowManager = windowManager;

    const bool supported = m_windowManager && m_windowManager->isSupported();
    m_addButton->setEnabled(supported);

    if (!supported) {
        m_hintLabel->setText(QStringLiteral(
            "%1\n\nOpen this window from the tray icon to browse managed applications.")
                                 .arg(m_windowManager ? m_windowManager->supportMessage()
                                                       : QStringLiteral("Window management is unavailable.")));
    } else {
        m_hintLabel->setText(QStringLiteral(
            "Hidden applications stay running but are removed from the taskbar until you restore them.\n\n"
            "Tip: use Quit Tray Manager (below or from the tray menu) to restore everything before exiting.\n"
            "If Windows force-kills the app from Task Manager, hidden windows might remain off the taskbar."));
    }
}

void MainWindow::setHiddenWindows(const QVector<AppWindowInfo> &windows)
{
    m_windows = windows;
    rebuildList();
    updateButtons();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    event->ignore();
    hide();
}

void MainWindow::rebuildList()
{
    m_list->clear();

    for (const AppWindowInfo &window : std::as_const(m_windows)) {
        auto *item = new QListWidgetItem(formatEntry(window), m_list);
        item->setData(WindowIdRole, QVariant::fromValue<qulonglong>(static_cast<qulonglong>(window.id)));
    }

    if (m_list->count() == 0) {
        auto *placeholder = new QListWidgetItem(QStringLiteral("No applications are hidden yet."), m_list);
        placeholder->setFlags(placeholder->flags() & ~Qt::ItemIsSelectable);
    }
}

void MainWindow::updateButtons()
{
    const std::uintptr_t id = selectedWindowId();
    const bool hasSelection = id != 0;
    m_showButton->setEnabled(hasSelection);
    m_restoreButton->setEnabled(hasSelection);
    m_restoreAllButton->setEnabled(!m_windows.isEmpty());
}

std::uintptr_t MainWindow::selectedWindowId() const
{
    QListWidgetItem *item = m_list->currentItem();
    if (!item) {
        return 0;
    }

    const QVariant data = item->data(WindowIdRole);
    if (!data.isValid()) {
        return 0;
    }

    return static_cast<std::uintptr_t>(data.toULongLong());
}
