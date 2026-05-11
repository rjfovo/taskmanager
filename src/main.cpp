#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QIcon>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QUrl>

#include "dbusclient.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    app.setOrganizationName("cutefishos");
    app.setApplicationName("taskmanager");
    app.setApplicationDisplayName("任务管理器");
    app.setApplicationVersion("1.0.0");
    app.setDesktopFileName("TaskManager");

    // 设置应用图标
    QIcon appIcon = QIcon::fromTheme("system-monitor");
    if (appIcon.isNull()) {
        QString iconPath = QDir(QApplication::applicationDirPath()).filePath("TaskManager.svg");
        if (QFile::exists(iconPath)) {
            appIcon = QIcon(iconPath);
        }
    }
    app.setWindowIcon(appIcon);

    // 创建 QML 引擎
    QQmlApplicationEngine engine;

    // 创建 D-Bus 客户端（通过 D-Bus 与 taskmanagerd 守护进程通信）
    DBusClient *dbusClient = new DBusClient(&engine);

    engine.rootContext()->setContextProperty("processManager", dbusClient);

    // 加载 QML 主文件
    const QUrl url(QStringLiteral("qrc:/qt/qml/taskmanager/qml/main.qml"));
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, []() { QCoreApplication::exit(-1); });

    engine.load(url);

    int ret = app.exec();
    return ret;
}
