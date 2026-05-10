#include "servicemanager.h"
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>
#include <QDebug>

ServiceManager::ServiceManager(QObject *parent)
    : QAbstractListModel(parent)
{
    m_timer = new QTimer(this);
    m_timer->setInterval(10000);
    connect(m_timer, &QTimer::timeout, this, &ServiceManager::refreshServices);
    m_timer->start();

    QTimer::singleShot(100, this, &ServiceManager::refreshServices);
}

int ServiceManager::rowCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)
    return m_services.size();
}

QVariant ServiceManager::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_services.size())
        return QVariant();

    const ServiceInfo &service = m_services.at(index.row());

    switch (role) {
    case NameRole: return service.name;
    case DescriptionRole: return service.description;
    case StatusRole: return service.status;
    case PidRole: return service.pid;
    case IsEnabledRole: return service.isEnabled;
    default: return QVariant();
    }
}

QHash<int, QByteArray> ServiceManager::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[NameRole] = "name";
    roles[DescriptionRole] = "description";
    roles[StatusRole] = "status";
    roles[PidRole] = "pid";
    roles[IsEnabledRole] = "isEnabled";
    return roles;
}

void ServiceManager::startService(int index)
{
    if (index < 0 || index >= m_services.size())
        return;

    QProcess *process = new QProcess(this);
    process->start("systemctl", QStringList() << "start" << m_services[index].name);
    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, process](int exitCode, QProcess::ExitStatus status) {
        Q_UNUSED(status)
        if (exitCode == 0) {
            emit serviceActionCompleted(QString("服务 %1 已启动").arg(process->property("serviceName").toString()));
            refreshServices();
        } else {
            emit serviceActionCompleted(QString("启动服务 %1 失败").arg(process->property("serviceName").toString()));
        }
        process->deleteLater();
    });
    process->setProperty("serviceName", m_services[index].name);
}

void ServiceManager::stopService(int index)
{
    if (index < 0 || index >= m_services.size())
        return;

    QProcess *process = new QProcess(this);
    process->start("systemctl", QStringList() << "stop" << m_services[index].name);
    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, process](int exitCode, QProcess::ExitStatus status) {
        Q_UNUSED(status)
        if (exitCode == 0) {
            emit serviceActionCompleted(QString("服务 %1 已停止").arg(process->property("serviceName").toString()));
            refreshServices();
        } else {
            emit serviceActionCompleted(QString("停止服务 %1 失败").arg(process->property("serviceName").toString()));
        }
        process->deleteLater();
    });
    process->setProperty("serviceName", m_services[index].name);
}

void ServiceManager::restartService(int index)
{
    if (index < 0 || index >= m_services.size())
        return;

    QProcess *process = new QProcess(this);
    process->start("systemctl", QStringList() << "restart" << m_services[index].name);
    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, process](int exitCode, QProcess::ExitStatus status) {
        Q_UNUSED(status)
        if (exitCode == 0) {
            emit serviceActionCompleted(QString("服务 %1 已重启").arg(process->property("serviceName").toString()));
            refreshServices();
        } else {
            emit serviceActionCompleted(QString("重启服务 %1 失败").arg(process->property("serviceName").toString()));
        }
        process->deleteLater();
    });
    process->setProperty("serviceName", m_services[index].name);
}

void ServiceManager::enableService(int index)
{
    if (index < 0 || index >= m_services.size())
        return;

    QProcess *process = new QProcess(this);
    process->start("systemctl", QStringList() << "enable" << m_services[index].name);
    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, process](int exitCode, QProcess::ExitStatus status) {
        Q_UNUSED(status)
        if (exitCode == 0) {
            emit serviceActionCompleted(QString("服务 %1 已启用").arg(process->property("serviceName").toString()));
            refreshServices();
        } else {
            emit serviceActionCompleted(QString("启用服务 %1 失败").arg(process->property("serviceName").toString()));
        }
        process->deleteLater();
    });
    process->setProperty("serviceName", m_services[index].name);
}

void ServiceManager::disableService(int index)
{
    if (index < 0 || index >= m_services.size())
        return;

    QProcess *process = new QProcess(this);
    process->start("systemctl", QStringList() << "disable" << m_services[index].name);
    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, process](int exitCode, QProcess::ExitStatus status) {
        Q_UNUSED(status)
        if (exitCode == 0) {
            emit serviceActionCompleted(QString("服务 %1 已禁用").arg(process->property("serviceName").toString()));
            refreshServices();
        } else {
            emit serviceActionCompleted(QString("禁用服务 %1 失败").arg(process->property("serviceName").toString()));
        }
        process->deleteLater();
    });
    process->setProperty("serviceName", m_services[index].name);
}

void ServiceManager::refreshServices()
{
    readServices();
    emit serviceListChanged();
}

void ServiceManager::readServices()
{
    m_services.clear();

    QProcess process;
    process.start("systemctl", QStringList() << "list-units" << "--type=service" << "--all" << "--no-pager" << "--no-legend");
    if (!process.waitForFinished(10000))
        return;

    QString output = QString::fromUtf8(process.readAllStandardOutput());
    QStringList lines = output.split('\n', Qt::SkipEmptyParts);

    for (const QString &line : lines) {
        QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        if (parts.size() < 4)
            continue;

        ServiceInfo info;
        info.name = parts[0];
        info.status = parts[2]; // active/inactive
        info.isEnabled = (parts[3] == "enabled");

        // 获取描述
        QProcess descProcess;
        descProcess.start("systemctl", QStringList() << "show" << info.name << "--property=Description" << "--no-pager");
        if (descProcess.waitForFinished(3000)) {
            QString descOutput = QString::fromUtf8(descProcess.readAllStandardOutput()).trimmed();
            if (descOutput.startsWith("Description="))
                info.description = descOutput.mid(12);
        }

        // 获取 PID
        QProcess pidProcess;
        pidProcess.start("systemctl", QStringList() << "show" << info.name << "--property=MainPID" << "--no-pager");
        if (pidProcess.waitForFinished(3000)) {
            QString pidOutput = QString::fromUtf8(pidProcess.readAllStandardOutput()).trimmed();
            if (pidOutput.startsWith("MainPID="))
                info.pid = pidOutput.mid(8).toInt();
        }

        m_services.append(info);
    }

    beginResetModel();
    endResetModel();
}
