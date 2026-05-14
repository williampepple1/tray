#include "TrayController.h"

#include <QApplication>
#include <QMessageBox>
#include <QSystemTrayIcon>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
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
    trayController.show();

    return QApplication::exec();
}
