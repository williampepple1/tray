#pragma once

#include "window/WindowManager.h"

#include <QDialog>

#include <optional>

class QListWidget;
class QPushButton;

class WindowPickerDialog final : public QDialog
{
    Q_OBJECT

public:
    static std::optional<AppWindowInfo> selectWindow(WindowManager *windowManager, QWidget *parent = nullptr);

private:
    explicit WindowPickerDialog(WindowManager *windowManager, QWidget *parent = nullptr);

    void refreshWindows();
    std::optional<AppWindowInfo> selectedWindow() const;
    void updateAcceptState();

    WindowManager *m_windowManager = nullptr;
    QListWidget *m_windowList = nullptr;
    QPushButton *m_hideButton = nullptr;
};
