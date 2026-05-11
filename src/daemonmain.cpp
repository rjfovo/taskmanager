#include "taskmanagerdaemon.h"
#include <QCoreApplication>
#include <QDebug>
#include <unistd.h>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    app.setApplicationName("taskmanagerd");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("CutefishOS");

    // 检查是否以 root 权限运行
    if (geteuid() != 0) {
        qCritical() << "taskmanagerd must be run as root";
        return 1;
    }

    TaskManagerDaemon daemon;

    if (!daemon.registerService()) {
        qCritical() << "Failed to register D-Bus service";
        return 1;
    }

    qInfo() << "TaskManager Daemon started successfully";

    return app.exec();
}
