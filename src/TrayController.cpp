#include "TrayController.h"

#include "MainWindow.h"
#include "WindowPickerDialog.h"

#ifdef Q_OS_WIN
#include "window/WindowsWindowManager.h"
#else
#include "window/UnsupportedWindowManager.h"
#endif

#include <QAction>
#include <QApplication>
#include <QIcon>
#include <QMessageBox>
#include <QStyle>

#include <algorithm>
#include <utility>

namespace {

std::unique_ptr<WindowManager> createWindowManager()
{
#ifdef Q_OS_WIN
    return std::make_unique<WindowsWindowManager>();
#else
    return std::make_unique<UnsupportedWindowManager>();
#endif
}

QString displayName(const AppWindowInfo &window)
{
    if (window.processName.isEmpty()) {
        return window.title;
    }

    return QStringLiteral("%1 (%2)").arg(window.title, window.processName);
}

QIcon trayIcon()
{
    const QIcon branded(QStringLiteral(":/icons/tray_icon.png"));
    if (!branded.isNull()) {
        return branded;
    }

    return QApplication::style()->standardIcon(QStyle::SP_ComputerIcon);
}

} // namespace

TrayController::TrayController(QObject *parent)
    : QObject(parent)
    , m_trayIcon(trayIcon(), this)
    , m_windowManager(createWindowManager())
{
    m_mainWindow = std::make_unique<MainWindow>();
    m_mainWindow->setWindowManager(m_windowManager.get());
    connect(m_mainWindow.get(), &MainWindow::addApplicationRequested, this, &TrayController::addWindow);
    connect(m_mainWindow.get(), &MainWindow::showApplicationRequested, this, [this](quintptr windowId) {
        bringWindowToFront(static_cast<std::uintptr_t>(windowId));
    });
    connect(m_mainWindow.get(), &MainWindow::restoreApplicationRequested, this, [this](quintptr windowId) {
        restoreWindow(static_cast<std::uintptr_t>(windowId));
    });
    connect(m_mainWindow.get(), &MainWindow::restoreAllRequested, this, &TrayController::restoreAll);
    connect(m_mainWindow.get(), &MainWindow::quitRequested, this, &TrayController::quit);

    m_trayIcon.setToolTip(QApplication::applicationName());
    m_trayIcon.setContextMenu(&m_menu);

    connect(&m_trayIcon, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
            showMainWindow();
        }
    });

    rebuildMenu();
}

TrayController::~TrayController()
{
    restoreAll();
}

void TrayController::show()
{
    m_trayIcon.show();

    if (!m_windowManager->isSupported()) {
        m_trayIcon.showMessage(QApplication::applicationName(),
                               m_windowManager->supportMessage(),
                               QSystemTrayIcon::Information,
                               5000);
    }
}

void TrayController::showMainWindow()
{
    m_mainWindow->setWindowManager(m_windowManager.get());
    m_mainWindow->setHiddenWindows(m_hiddenWindows);
    m_mainWindow->show();
    m_mainWindow->raise();
    m_mainWindow->activateWindow();
}

void TrayController::restoreManagedWindowsToTaskbar()
{
    restoreAll();
}

void TrayController::addWindow()
{
    if (!m_windowManager->isSupported()) {
        showUnsupportedMessage();
        return;
    }

    const auto selectedWindow = WindowPickerDialog::selectWindow(m_windowManager.get(), m_mainWindow.get());
    if (!selectedWindow.has_value()) {
        return;
    }

    const AppWindowInfo window = selectedWindow.value();
    if (!m_windowManager->hideFromTaskbar(window.id)) {
        QMessageBox::warning(m_mainWindow.get(),
                             QApplication::applicationName(),
                             QStringLiteral("Could not hide the selected window from the taskbar."));
        return;
    }

    const auto existing = std::find_if(m_hiddenWindows.cbegin(), m_hiddenWindows.cend(), [&window](const AppWindowInfo &item) {
        return item.id == window.id;
    });
    if (existing == m_hiddenWindows.cend()) {
        m_hiddenWindows.append(window);
    }

    rebuildMenu();
}

void TrayController::restoreWindow(std::uintptr_t windowId)
{
    m_windowManager->restoreToTaskbar(windowId);
    m_hiddenWindows.erase(std::remove_if(m_hiddenWindows.begin(),
                                         m_hiddenWindows.end(),
                                         [windowId](const AppWindowInfo &window) {
                                             return window.id == windowId;
                                         }),
                          m_hiddenWindows.end());
    rebuildMenu();
}

void TrayController::bringWindowToFront(std::uintptr_t windowId)
{
    m_windowManager->bringToFront(windowId);
}

void TrayController::restoreAll()
{
    for (const AppWindowInfo &window : std::as_const(m_hiddenWindows)) {
        m_windowManager->restoreToTaskbar(window.id);
    }

    m_hiddenWindows.clear();
    rebuildMenu();
}

void TrayController::quit()
{
    restoreAll();
    QApplication::quit();
}

void TrayController::syncMainWindow()
{
    m_mainWindow->setWindowManager(m_windowManager.get());
    m_mainWindow->setHiddenWindows(m_hiddenWindows);
}

void TrayController::rebuildMenu()
{
    m_menu.clear();

    QAction *openAction = m_menu.addAction(QStringLiteral("Open Qt Tray Manager"));
    connect(openAction, &QAction::triggered, this, &TrayController::showMainWindow);

    m_menu.addSeparator();

    QAction *addAction = m_menu.addAction(QStringLiteral("Add open app to tray..."));
    connect(addAction, &QAction::triggered, this, &TrayController::addWindow);
    addAction->setEnabled(m_windowManager->isSupported());

    if (!m_windowManager->isSupported()) {
        QAction *unsupportedAction = m_menu.addAction(QStringLiteral("External app hiding is unsupported on this OS"));
        connect(unsupportedAction, &QAction::triggered, this, &TrayController::showUnsupportedMessage);
    }

    if (!m_hiddenWindows.isEmpty()) {
        m_menu.addSeparator();

        for (const AppWindowInfo &window : std::as_const(m_hiddenWindows)) {
            QMenu *windowMenu = m_menu.addMenu(displayName(window));

            QAction *showAction = windowMenu->addAction(QStringLiteral("Show"));
            connect(showAction, &QAction::triggered, this, [this, id = window.id] {
                bringWindowToFront(id);
            });

            QAction *restoreAction = windowMenu->addAction(QStringLiteral("Restore to taskbar"));
            connect(restoreAction, &QAction::triggered, this, [this, id = window.id] {
                restoreWindow(id);
            });
        }

        m_menu.addSeparator();
        QAction *restoreAllAction = m_menu.addAction(QStringLiteral("Restore all"));
        connect(restoreAllAction, &QAction::triggered, this, &TrayController::restoreAll);
    }

    m_menu.addSeparator();
    QAction *quitAction = m_menu.addAction(QStringLiteral("Quit"));
    connect(quitAction, &QAction::triggered, this, &TrayController::quit);

    syncMainWindow();
}

void TrayController::showUnsupportedMessage()
{
    QMessageBox::information(m_mainWindow.get(), QApplication::applicationName(), m_windowManager->supportMessage());
}
