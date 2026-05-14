#include "WindowPickerDialog.h"

#include <QAbstractItemView>
#include <QDialogButtonBox>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVariant>
#include <QVBoxLayout>

namespace {

constexpr int WindowIdRole = Qt::UserRole;
constexpr int WindowTitleRole = Qt::UserRole + 1;
constexpr int ProcessNameRole = Qt::UserRole + 2;

QString displayName(const AppWindowInfo &window)
{
    if (window.processName.isEmpty()) {
        return window.title;
    }

    return QStringLiteral("%1 (%2)").arg(window.title, window.processName);
}

} // namespace

std::optional<AppWindowInfo> WindowPickerDialog::selectWindow(WindowManager *windowManager, QWidget *parent)
{
    WindowPickerDialog dialog(windowManager, parent);
    if (dialog.exec() != QDialog::Accepted) {
        return std::nullopt;
    }

    return dialog.selectedWindow();
}

WindowPickerDialog::WindowPickerDialog(WindowManager *windowManager, QWidget *parent)
    : QDialog(parent)
    , m_windowManager(windowManager)
{
    setWindowTitle(QStringLiteral("Add open app to tray"));
    resize(520, 420);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(QStringLiteral("Choose an open app window to hide from the taskbar:"), this));

    m_windowList = new QListWidget(this);
    m_windowList->setSelectionMode(QAbstractItemView::SingleSelection);
    layout->addWidget(m_windowList);

    auto *buttonBox = new QDialogButtonBox(this);
    auto *refreshButton = buttonBox->addButton(QStringLiteral("Refresh"), QDialogButtonBox::ActionRole);
    m_hideButton = buttonBox->addButton(QStringLiteral("Add to tray"), QDialogButtonBox::AcceptRole);
    buttonBox->addButton(QDialogButtonBox::Cancel);
    layout->addWidget(buttonBox);

    connect(refreshButton, &QPushButton::clicked, this, &WindowPickerDialog::refreshWindows);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &WindowPickerDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &WindowPickerDialog::reject);
    connect(m_windowList, &QListWidget::itemSelectionChanged, this, &WindowPickerDialog::updateAcceptState);
    connect(m_windowList, &QListWidget::itemDoubleClicked, this, [this] {
        if (m_hideButton->isEnabled()) {
            accept();
        }
    });

    refreshWindows();
}

void WindowPickerDialog::refreshWindows()
{
    m_windowList->clear();

    if (!m_windowManager) {
        updateAcceptState();
        return;
    }

    const QVector<AppWindowInfo> windows = m_windowManager->listWindows();
    for (const AppWindowInfo &window : windows) {
        auto *item = new QListWidgetItem(displayName(window), m_windowList);
        item->setData(WindowIdRole, QVariant::fromValue<qulonglong>(static_cast<qulonglong>(window.id)));
        item->setData(WindowTitleRole, window.title);
        item->setData(ProcessNameRole, window.processName);
    }

    if (m_windowList->count() == 0) {
        auto *item = new QListWidgetItem(QStringLiteral("No suitable app windows were found."), m_windowList);
        item->setFlags(item->flags() & ~Qt::ItemIsSelectable);
    }

    updateAcceptState();
}

std::optional<AppWindowInfo> WindowPickerDialog::selectedWindow() const
{
    QListWidgetItem *item = m_windowList->currentItem();
    if (!item || !item->data(WindowIdRole).isValid()) {
        return std::nullopt;
    }

    AppWindowInfo window;
    window.id = static_cast<std::uintptr_t>(item->data(WindowIdRole).toULongLong());
    window.title = item->data(WindowTitleRole).toString();
    window.processName = item->data(ProcessNameRole).toString();
    return window;
}

void WindowPickerDialog::updateAcceptState()
{
    m_hideButton->setEnabled(selectedWindow().has_value());
}
