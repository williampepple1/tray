#pragma once

#include "WindowManager.h"

class UnsupportedWindowManager final : public WindowManager
{
public:
    bool isSupported() const override
    {
        return false;
    }

    QString supportMessage() const override
    {
        return QStringLiteral("Hiding external applications from the taskbar is currently supported on Windows only.");
    }

    QVector<AppWindowInfo> listWindows() const override
    {
        return {};
    }

    bool hideFromTaskbar(std::uintptr_t) override
    {
        return false;
    }

    bool restoreToTaskbar(std::uintptr_t) override
    {
        return false;
    }

    bool bringToFront(std::uintptr_t) override
    {
        return false;
    }
};
