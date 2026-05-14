#pragma once

#include <QString>
#include <QVector>

#include <cstdint>

struct AppWindowInfo
{
    std::uintptr_t id = 0;
    QString title;
    QString processName;
};

class WindowManager
{
public:
    virtual ~WindowManager() = default;

    virtual bool isSupported() const = 0;
    virtual QString supportMessage() const = 0;
    virtual QVector<AppWindowInfo> listWindows() const = 0;
    virtual bool hideFromTaskbar(std::uintptr_t windowId) = 0;
    virtual bool restoreToTaskbar(std::uintptr_t windowId) = 0;
    virtual bool bringToFront(std::uintptr_t windowId) = 0;
};
