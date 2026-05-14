#include "TrayController.h"

#include <QApplication>
#include <QIcon>
#include <QMessageBox>
#include <QSystemTrayIcon>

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
    trayController.show();

    return QApplication::exec();
}
