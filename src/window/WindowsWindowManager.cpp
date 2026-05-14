#include "WindowsWindowManager.h"

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <QFileInfo>

#include <algorithm>
#include <string>

namespace {

HWND toHwnd(std::uintptr_t windowId)
{
    return reinterpret_cast<HWND>(windowId);
}

std::uintptr_t toWindowId(HWND hwnd)
{
    return reinterpret_cast<std::uintptr_t>(hwnd);
}

QString getWindowTitle(HWND hwnd)
{
    const int length = GetWindowTextLengthW(hwnd);
    if (length <= 0) {
        return {};
    }

    std::wstring buffer(static_cast<std::size_t>(length) + 1, L'\0');
    const int copied = GetWindowTextW(hwnd, buffer.data(), static_cast<int>(buffer.size()));
    if (copied <= 0) {
        return {};
    }

    return QString::fromWCharArray(buffer.data(), copied).trimmed();
}

QString getProcessName(HWND hwnd)
{
    DWORD processId = 0;
    GetWindowThreadProcessId(hwnd, &processId);
    if (processId == 0) {
        return {};
    }

    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, processId);
    if (!process) {
        return {};
    }

    wchar_t path[MAX_PATH] = {};
    DWORD size = MAX_PATH;
    const bool ok = QueryFullProcessImageNameW(process, 0, path, &size);
    CloseHandle(process);

    if (!ok || size == 0) {
        return {};
    }

    return QFileInfo(QString::fromWCharArray(path, static_cast<int>(size))).fileName();
}

bool isCandidateWindow(HWND hwnd, DWORD currentProcessId)
{
    if (!IsWindowVisible(hwnd) || hwnd == GetShellWindow()) {
        return false;
    }

    DWORD processId = 0;
    GetWindowThreadProcessId(hwnd, &processId);
    if (processId == 0 || processId == currentProcessId) {
        return false;
    }

    if (GetAncestor(hwnd, GA_ROOT) != hwnd) {
        return false;
    }

    const LONG_PTR extendedStyle = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if ((extendedStyle & WS_EX_TOOLWINDOW) != 0) {
        return false;
    }

    const HWND owner = GetWindow(hwnd, GW_OWNER);
    if (owner != nullptr && (extendedStyle & WS_EX_APPWINDOW) == 0) {
        return false;
    }

    return !getWindowTitle(hwnd).isEmpty();
}

void refreshTaskbarRegistration(HWND hwnd, bool showAgain)
{
    ShowWindow(hwnd, SW_HIDE);
    SetWindowPos(hwnd,
                 nullptr,
                 0,
                 0,
                 0,
                 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);

    if (showAgain) {
        ShowWindow(hwnd, SW_SHOW);
    }
}

struct EnumContext
{
    QVector<AppWindowInfo> windows;
    DWORD currentProcessId = 0;
};

BOOL CALLBACK enumWindowsProc(HWND hwnd, LPARAM lParam)
{
    auto *context = reinterpret_cast<EnumContext *>(lParam);
    if (!isCandidateWindow(hwnd, context->currentProcessId)) {
        return TRUE;
    }

    context->windows.append({
        toWindowId(hwnd),
        getWindowTitle(hwnd),
        getProcessName(hwnd),
    });

    return TRUE;
}

} // namespace

bool WindowsWindowManager::isSupported() const
{
    return true;
}

QString WindowsWindowManager::supportMessage() const
{
    return QStringLiteral("Windows taskbar hiding is available.");
}

QVector<AppWindowInfo> WindowsWindowManager::listWindows() const
{
    EnumContext context;
    context.currentProcessId = GetCurrentProcessId();

    EnumWindows(enumWindowsProc, reinterpret_cast<LPARAM>(&context));

    std::sort(context.windows.begin(), context.windows.end(), [](const AppWindowInfo &left, const AppWindowInfo &right) {
        return QString::localeAwareCompare(left.title, right.title) < 0;
    });

    return context.windows;
}

bool WindowsWindowManager::hideFromTaskbar(std::uintptr_t windowId)
{
    HWND hwnd = toHwnd(windowId);
    if (!IsWindow(hwnd)) {
        return false;
    }

    const LONG_PTR originalStyle = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if (!m_originalExtendedStyles.contains(windowId)) {
        m_originalExtendedStyles.insert(windowId, static_cast<qintptr>(originalStyle));
    }

    const LONG_PTR hiddenStyle = (originalStyle & ~WS_EX_APPWINDOW) | WS_EX_TOOLWINDOW;
    SetLastError(0);
    if (SetWindowLongPtrW(hwnd, GWL_EXSTYLE, hiddenStyle) == 0 && GetLastError() != 0) {
        return false;
    }

    refreshTaskbarRegistration(hwnd, IsWindowVisible(hwnd));
    return true;
}

bool WindowsWindowManager::restoreToTaskbar(std::uintptr_t windowId)
{
    HWND hwnd = toHwnd(windowId);
    if (!IsWindow(hwnd)) {
        m_originalExtendedStyles.remove(windowId);
        return false;
    }

    const bool hasOriginalStyle = m_originalExtendedStyles.contains(windowId);
    const qintptr originalStyle = hasOriginalStyle ? m_originalExtendedStyles.take(windowId) : 0;
    const LONG_PTR restoredStyle = hasOriginalStyle
        ? static_cast<LONG_PTR>(originalStyle)
        : ((GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & ~WS_EX_TOOLWINDOW) | WS_EX_APPWINDOW);

    SetLastError(0);
    if (SetWindowLongPtrW(hwnd, GWL_EXSTYLE, restoredStyle) == 0 && GetLastError() != 0) {
        return false;
    }

    refreshTaskbarRegistration(hwnd, IsWindowVisible(hwnd));
    return true;
}

bool WindowsWindowManager::bringToFront(std::uintptr_t windowId)
{
    HWND hwnd = toHwnd(windowId);
    if (!IsWindow(hwnd)) {
        return false;
    }

    if (IsIconic(hwnd)) {
        ShowWindow(hwnd, SW_RESTORE);
    } else {
        ShowWindow(hwnd, SW_SHOW);
    }

    SetForegroundWindow(hwnd);
    return true;
}
