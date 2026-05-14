#pragma once

#include "window/WindowManager.h"

#include <QMenu>
#include <QObject>
#include <QSystemTrayIcon>
#include <QVector>

#include <memory>

class QAction;
class MainWindow;

class TrayController final : public QObject
{
    Q_OBJECT

public:
    explicit TrayController(QObject *parent = nullptr);
    ~TrayController() override;

    void show();

    /** Used by native session handlers to release windows without quitting. */
    void restoreManagedWindowsToTaskbar();

public slots:
    void showMainWindow();

private:
    void addWindow();
    void restoreWindow(std::uintptr_t windowId);
    void bringWindowToFront(std::uintptr_t windowId);
    void restoreAll();
    void quit();
    void rebuildMenu();
    void syncMainWindow();
    void showUnsupportedMessage();

    QSystemTrayIcon m_trayIcon;
    QMenu m_menu;
    std::unique_ptr<WindowManager> m_windowManager;
    QVector<AppWindowInfo> m_hiddenWindows;
    std::unique_ptr<MainWindow> m_mainWindow;
};
