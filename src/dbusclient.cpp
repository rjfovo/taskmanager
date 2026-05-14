#include "dbusclient.h"
#include <QDBusConnection>
#include <QDBusPendingCall>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDebug>

DBusClient::DBusClient(QObject *parent)
    : QAbstractListModel(parent)
    , m_interface(nullptr)
{
    // 连接到系统总线上的 taskmanagerd 服务
    m_interface = new QDBusInterface(
        "com.cutefishos.TaskManagerDaemon",
        "/com/cutefishos/TaskManagerDaemon",
        "com.cutefishos.TaskManagerDaemon",
        QDBusConnection::systemBus(),
        this);

    if (!m_interface->isValid()) {
        qWarning() << "Failed to connect to TaskManagerDaemon D-Bus service:"
                    << QDBusConnection::systemBus().lastError().message();
        qWarning() << "Please ensure taskmanagerd service is running:"
                    << "sudo systemctl start taskmanagerd";
    }

    // 每1.5秒刷新一次数据
    m_refreshTimer = new QTimer(this);
    connect(m_refreshTimer, &QTimer::timeout, this, &DBusClient::refreshData);
    m_refreshTimer->start(1500);

    // 立即刷新一次
    refreshData();
}

DBusClient::~DBusClient()
{
}

QString DBusClient::callMethod(const QString &method)
{
    if (!m_interface || !m_interface->isValid()) {
        return "[]";
    }

    QDBusReply<QString> reply = m_interface->call(method);
    if (reply.isValid()) {
        return reply.value();
    }

    qWarning() << "D-Bus call failed:" << method << reply.error().message();
    return "[]";
}

void DBusClient::refreshData()
{
    if (!m_interface || !m_interface->isValid()) {
        return;
    }

    // 获取进程列表
    QString processesJson = callMethod("getAllProcesses");
    QJsonDocument doc = QJsonDocument::fromJson(processesJson.toUtf8());
    QJsonArray arr = doc.array();

    beginResetModel();
    m_processes.clear();

    for (const QJsonValue &val : arr) {
        QJsonObject obj = val.toObject();
        ProcessData data;
        data.pid = obj["pid"].toInt();
        data.name = obj["name"].toString();
        data.displayName = obj["displayName"].toString();
        data.iconPath = obj["iconPath"].toString();
        data.status = obj["status"].toString();
        data.user = obj["user"].toString();
        data.cpuUsage = obj["cpuUsage"].toDouble();
        data.memoryUsage = obj["memoryUsage"].toDouble();
        data.diskReadSpeed = obj["diskReadSpeed"].toDouble();
        data.diskWriteSpeed = obj["diskWriteSpeed"].toDouble();
        data.networkDownloadSpeed = obj["networkDownloadSpeed"].toDouble();
        data.networkUploadSpeed = obj["networkUploadSpeed"].toDouble();
        data.isUserProcess = obj["isUserProcess"].toBool();
        data.memoryBytes = obj["memoryBytes"].toVariant().toLongLong();
        data.threadCount = obj["threadCount"].toInt();
        data.handleCount = obj["handleCount"].toInt();
        data.uptime = obj["uptime"].toVariant().toLongLong();
        m_processes.append(data);
    }

    endResetModel();

    // 获取总计数据
    QDBusReply<double> cpuReply = m_interface->call("getTotalCpuUsage");
    if (cpuReply.isValid()) m_totalCpuUsage = cpuReply.value();

    QDBusReply<double> memReply = m_interface->call("getTotalMemoryUsage");
    if (memReply.isValid()) m_totalMemoryUsage = memReply.value();

    QString diskSpeed = callMethod("getTotalDiskSpeed");
    QStringList diskParts = diskSpeed.split(',');
    if (diskParts.size() >= 2) {
        m_totalDiskReadSpeed = diskParts[0].toDouble();
        m_totalDiskWriteSpeed = diskParts[1].toDouble();
    }

    QString netSpeed = callMethod("getTotalNetworkSpeed");
    QStringList netParts = netSpeed.split(',');
    if (netParts.size() >= 2) {
        m_totalNetworkDownloadSpeed = netParts[0].toDouble();
        m_totalNetworkUploadSpeed = netParts[1].toDouble();
    }

    QDBusReply<int> threadReply = m_interface->call("getTotalThreadCount");
    if (threadReply.isValid()) m_totalThreadCount = threadReply.value();

    QDBusReply<int> handleReply = m_interface->call("getTotalHandleCount");
    if (handleReply.isValid()) m_totalHandleCount = handleReply.value();

    // 刷新后重新应用排序
    if (!m_sortColumn.isEmpty()) {
        std::sort(m_processes.begin(), m_processes.end(),
                  [this](const ProcessData &a, const ProcessData &b) {
            int cmp = 0;
            const QString &column = m_sortColumn;
            if (column == "name") {
                cmp = QString::localeAwareCompare(a.displayName.isEmpty() ? a.name : a.displayName,
                                                  b.displayName.isEmpty() ? b.name : b.displayName);
            } else if (column == "status") {
                cmp = QString::localeAwareCompare(a.status, b.status);
            } else if (column == "cpu") {
                if (a.cpuUsage < b.cpuUsage) cmp = -1;
                else if (a.cpuUsage > b.cpuUsage) cmp = 1;
            } else if (column == "memory") {
                if (a.memoryBytes < b.memoryBytes) cmp = -1;
                else if (a.memoryBytes > b.memoryBytes) cmp = 1;
            } else if (column == "disk") {
                double aDisk = a.diskReadSpeed + a.diskWriteSpeed;
                double bDisk = b.diskReadSpeed + b.diskWriteSpeed;
                if (aDisk < bDisk) cmp = -1;
                else if (aDisk > bDisk) cmp = 1;
            } else if (column == "network") {
                double aNet = a.networkDownloadSpeed + a.networkUploadSpeed;
                double bNet = b.networkDownloadSpeed + b.networkUploadSpeed;
                if (aNet < bNet) cmp = -1;
                else if (aNet > bNet) cmp = 1;
            } else if (column == "pid") {
                if (a.pid < b.pid) cmp = -1;
                else if (a.pid > b.pid) cmp = 1;
            } else if (column == "user") {
                cmp = QString::localeAwareCompare(a.user, b.user);
            } else if (column == "threads") {
                if (a.threadCount < b.threadCount) cmp = -1;
                else if (a.threadCount > b.threadCount) cmp = 1;
            }
            return m_sortAscending ? cmp < 0 : cmp > 0;
        });
    }

    emit dataChanged();
}

void DBusClient::sortByColumn(const QString &column, bool ascending)
{
    // 保存排序状态，刷新后重新应用
    m_sortColumn = column;
    m_sortAscending = ascending;

    std::sort(m_processes.begin(), m_processes.end(),
              [&column, ascending](const ProcessData &a, const ProcessData &b) {
        int cmp = 0;
        if (column == "name") {
            cmp = QString::localeAwareCompare(a.displayName.isEmpty() ? a.name : a.displayName,
                                              b.displayName.isEmpty() ? b.name : b.displayName);
        } else if (column == "status") {
            cmp = QString::localeAwareCompare(a.status, b.status);
        } else if (column == "cpu") {
            if (a.cpuUsage < b.cpuUsage) cmp = -1;
            else if (a.cpuUsage > b.cpuUsage) cmp = 1;
        } else if (column == "memory") {
            if (a.memoryBytes < b.memoryBytes) cmp = -1;
            else if (a.memoryBytes > b.memoryBytes) cmp = 1;
        } else if (column == "disk") {
            double aDisk = a.diskReadSpeed + a.diskWriteSpeed;
            double bDisk = b.diskReadSpeed + b.diskWriteSpeed;
            if (aDisk < bDisk) cmp = -1;
            else if (aDisk > bDisk) cmp = 1;
        } else if (column == "network") {
            double aNet = a.networkDownloadSpeed + a.networkUploadSpeed;
            double bNet = b.networkDownloadSpeed + b.networkUploadSpeed;
            if (aNet < bNet) cmp = -1;
            else if (aNet > bNet) cmp = 1;
        } else if (column == "pid") {
            if (a.pid < b.pid) cmp = -1;
            else if (a.pid > b.pid) cmp = 1;
        } else if (column == "user") {
            cmp = QString::localeAwareCompare(a.user, b.user);
        } else if (column == "threads") {
            if (a.threadCount < b.threadCount) cmp = -1;
            else if (a.threadCount > b.threadCount) cmp = 1;
        }
        return ascending ? cmp < 0 : cmp > 0;
    });
    beginResetModel();
    endResetModel();
}

int DBusClient::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) return 0;
    return m_processes.size();
}

QVariant DBusClient::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_processes.size())
        return QVariant();

    const ProcessData &proc = m_processes[index.row()];

    switch (role) {
    case PidRole: return proc.pid;
    case NameRole: return proc.name;
    case DisplayNameRole: return proc.displayName;
    case IconPathRole: return proc.iconPath;
    case StatusRole: return proc.status;
    case UserRole: return proc.user;
    case CpuUsageRole: return proc.cpuUsage;
    case MemoryUsageRole: return proc.memoryUsage;
    case DiskReadSpeedRole: return proc.diskReadSpeed;
    case DiskWriteSpeedRole: return proc.diskWriteSpeed;
    case NetworkDownloadSpeedRole: return proc.networkDownloadSpeed;
    case NetworkUploadSpeedRole: return proc.networkUploadSpeed;
    case IsUserProcessRole: return proc.isUserProcess;
    case MemoryBytesRole: return (qlonglong)proc.memoryBytes;
    case ThreadCountRole: return proc.threadCount;
    case HandleCountRole: return proc.handleCount;
    case UptimeRole: return (qlonglong)proc.uptime;
    default: return QVariant();
    }
}

QHash<int, QByteArray> DBusClient::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[PidRole] = "pid";
    roles[NameRole] = "name";
    roles[DisplayNameRole] = "displayName";
    roles[IconPathRole] = "iconPath";
    roles[StatusRole] = "status";
    roles[UserRole] = "user";
    roles[CpuUsageRole] = "cpuUsage";
    roles[MemoryUsageRole] = "memoryUsage";
    roles[DiskReadSpeedRole] = "diskReadSpeed";
    roles[DiskWriteSpeedRole] = "diskWriteSpeed";
    roles[NetworkDownloadSpeedRole] = "networkDownloadSpeed";
    roles[NetworkUploadSpeedRole] = "networkUploadSpeed";
    roles[IsUserProcessRole] = "isUserProcess";
    roles[MemoryBytesRole] = "memoryBytes";
    roles[ThreadCountRole] = "threadCount";
    roles[HandleCountRole] = "handleCount";
    roles[UptimeRole] = "uptime";
    return roles;
}

QString DBusClient::getCpuHistory() { return callMethod("getCpuHistory"); }
QString DBusClient::getPerCpuUsage() { return callMethod("getPerCpuUsage"); }
QString DBusClient::getMemoryHistory() { return callMethod("getMemoryHistory"); }
QString DBusClient::getDiskHistory() { return callMethod("getDiskHistory"); }
QString DBusClient::getNetworkHistory() { return callMethod("getNetworkHistory"); }
QString DBusClient::getGpuHistory() { return callMethod("getGpuHistory"); }
QString DBusClient::getCpuInfo() { return callMethod("getCpuInfo"); }
QString DBusClient::getMemoryInfo() { return callMethod("getMemoryInfo"); }
QString DBusClient::getDiskInfo() { return callMethod("getDiskInfo"); }
QString DBusClient::getNetworkInfo() { return callMethod("getNetworkInfo"); }
QString DBusClient::getGpuInfo() { return callMethod("getGpuInfo"); }
QString DBusClient::getUsers() { return callMethod("getUsers"); }
QString DBusClient::getServices() { return callMethod("getServices"); }

bool DBusClient::startService(const QString &serviceName)
{
    if (!m_interface || !m_interface->isValid()) return false;
    QDBusReply<bool> reply = m_interface->call("startService", serviceName);
    return reply.isValid() && reply.value();
}

bool DBusClient::stopService(const QString &serviceName)
{
    if (!m_interface || !m_interface->isValid()) return false;
    QDBusReply<bool> reply = m_interface->call("stopService", serviceName);
    return reply.isValid() && reply.value();
}

bool DBusClient::restartService(const QString &serviceName)
{
    if (!m_interface || !m_interface->isValid()) return false;
    QDBusReply<bool> reply = m_interface->call("restartService", serviceName);
    return reply.isValid() && reply.value();
}
