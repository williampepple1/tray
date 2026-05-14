#pragma once

#include "window/WindowManager.h"

#include <QWidget>

#include <cstdint>

class QListWidget;
class QPushButton;
class QLabel;

class MainWindow final : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

    void setWindowManager(WindowManager *windowManager);
    void setHiddenWindows(const QVector<AppWindowInfo> &windows);

signals:
    void addApplicationRequested();
    void showApplicationRequested(quintptr windowId);
    void restoreApplicationRequested(quintptr windowId);
    void restoreAllRequested();
    void quitRequested();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void rebuildList();
    void updateButtons();
    std::uintptr_t selectedWindowId() const;

    WindowManager *m_windowManager = nullptr;
    QVector<AppWindowInfo> m_windows;

    QLabel *m_hintLabel = nullptr;
    QListWidget *m_list = nullptr;
    QPushButton *m_addButton = nullptr;
    QPushButton *m_showButton = nullptr;
    QPushButton *m_restoreButton = nullptr;
    QPushButton *m_restoreAllButton = nullptr;
    QPushButton *m_quitButton = nullptr;
};
