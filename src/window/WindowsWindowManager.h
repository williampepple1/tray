#pragma once

#include "WindowManager.h"

#include <QHash>

class WindowsWindowManager final : public WindowManager
{
public:
    bool isSupported() const override;
    QString supportMessage() const override;
    QVector<AppWindowInfo> listWindows() const override;
    bool hideFromTaskbar(std::uintptr_t windowId) override;
    bool restoreToTaskbar(std::uintptr_t windowId) override;
    bool bringToFront(std::uintptr_t windowId) override;

private:
    QHash<std::uintptr_t, qintptr> m_originalExtendedStyles;
};
