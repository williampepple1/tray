#include "TrayController.h"

#include <QApplication>
#include <QIcon>
#include <QMessageBox>
#include <QSystemTrayIcon>

#if defined(Q_OS_WIN)
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <QAbstractNativeEventFilter>

#include <functional>
#endif

#if defined(Q_OS_WIN)
class SessionRestoreFilter final : public QAbstractNativeEventFilter
{
public:
    explicit SessionRestoreFilter(std::function<void()> restoreCallback)
        : m_restore(std::move(restoreCallback))
    {
    }

    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override
    {
        Q_UNUSED(result);

        if (eventType != "windows_generic_MSG") {
            return false;
        }

        const auto *msg = static_cast<const MSG *>(message);
        if (msg->message == WM_QUERYENDSESSION || msg->message == WM_ENDSESSION) {
            if (m_restore) {
                m_restore();
            }
        }

        return false;
    }

private:
    std::function<void()> m_restore;
};
#endif

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/tray_icon.png")));
    QApplication::setApplicationName(QStringLiteral("Qt Tray Manager"));
    QApplication::setOrganizationName(QStringLiteral("TrayManager"));
    QApplication::setQuitOnLastWindowClosed(false);

    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        QMessageBox::critical(nullptr,
                              QStringLiteral("Qt Tray Manager"),
                              QStringLiteral("No system tray is available on this desktop."));
        return 1;
    }

    TrayController trayController;

#if defined(Q_OS_WIN)
    SessionRestoreFilter sessionFilter([&trayController]() {
        trayController.restoreManagedWindowsToTaskbar();
    });
    app.installNativeEventFilter(&sessionFilter);
#endif

    trayController.show();

    return QApplication::exec();
}
