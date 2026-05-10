#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QIcon>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QUrl>

#include "processmanager.h"
#include "performancemonitor.h"
#include "systeminfomanager.h"
#include "diskmonitor.h"
#include "networkmonitor.h"
#include "gpumonitor.h"
#include "usermanager.h"
#include "servicemanager.h"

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

    // 创建并注册 C++ 对象到 QML
    ProcessManager *processManager = new ProcessManager(&engine);
    PerformanceMonitor *performanceMonitor = new PerformanceMonitor(&engine);
    SystemInfoManager *systemInfoManager = new SystemInfoManager(&engine);
    DiskMonitor *diskMonitor = new DiskMonitor(&engine);
    NetworkMonitor *networkMonitor = new NetworkMonitor(&engine);
    GpuMonitor *gpuMonitor = new GpuMonitor(&engine);
    UserManager *userManager = new UserManager(&engine);
    ServiceManager *serviceManager = new ServiceManager(&engine);

    engine.rootContext()->setContextProperty("processManager", processManager);
    engine.rootContext()->setContextProperty("performanceMonitor", performanceMonitor);
    engine.rootContext()->setContextProperty("systemInfo", systemInfoManager);
    engine.rootContext()->setContextProperty("diskMonitor", diskMonitor);
    engine.rootContext()->setContextProperty("networkMonitor", networkMonitor);
    engine.rootContext()->setContextProperty("gpuMonitor", gpuMonitor);
    engine.rootContext()->setContextProperty("userManager", userManager);
    engine.rootContext()->setContextProperty("serviceManager", serviceManager);

    // 加载 QML 主文件
    const QUrl url(QStringLiteral("qrc:/qt/qml/taskmanager/qml/main.qml"));
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, []() { QCoreApplication::exit(-1); });

    engine.load(url);

    int ret = app.exec();
    return ret;
}
