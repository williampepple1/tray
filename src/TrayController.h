#pragma once

#include "window/WindowManager.h"

#include <QMenu>
#include <QObject>
#include <QSystemTrayIcon>
#include <QVector>

#include <memory>

class QAction;

class TrayController final : public QObject
{
    Q_OBJECT

public:
    explicit TrayController(QObject *parent = nullptr);
    ~TrayController() override;

    void show();

private:
    void addWindow();
    void restoreWindow(std::uintptr_t windowId);
    void bringWindowToFront(std::uintptr_t windowId);
    void restoreAll();
    void quit();
    void rebuildMenu();
    void showUnsupportedMessage();

    QSystemTrayIcon m_trayIcon;
    QMenu m_menu;
    std::unique_ptr<WindowManager> m_windowManager;
    QVector<AppWindowInfo> m_hiddenWindows;
};
