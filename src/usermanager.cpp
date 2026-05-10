#include "usermanager.h"
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QRegularExpression>
#include <QDebug>
#include <unistd.h>
#include <pwd.h>

// 辅助函数：根据PID获取进程名称
static QString getProcessName(int pid)
{
    QFile commFile(QString("/proc/%1/comm").arg(pid));
    if (commFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString name = QString::fromUtf8(commFile.readAll()).trimmed();
        commFile.close();
        return name;
    }
    return QString::number(pid);
}

UserManager::UserManager(QObject *parent)
    : QAbstractListModel(parent)
{
    m_timer = new QTimer(this);
    m_timer->setInterval(5000);
    connect(m_timer, &QTimer::timeout, this, &UserManager::refreshUsers);
    m_timer->start();

    QTimer::singleShot(100, this, &UserManager::refreshUsers);
}

int UserManager::rowCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)
    return m_users.size();
}

QVariant UserManager::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_users.size())
        return QVariant();

    const UserInfo &user = m_users.at(index.row());

    switch (role) {
    case UsernameRole: return user.username;
    case DisplayNameRole: return user.displayName;
    case IsActiveRole: return user.isActive;
    case CpuUsageRole: return user.cpuUsage;
    case MemoryUsageRole: return user.memoryUsage;
    case DiskUsageRole: return user.diskUsage;
    case NetworkUsageRole: return user.networkUsage;
    case ProcessCountRole: return user.processes.size();
    default: return QVariant();
    }
}

QHash<int, QByteArray> UserManager::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[UsernameRole] = "username";
    roles[DisplayNameRole] = "displayName";
    roles[IsActiveRole] = "isActive";
    roles[CpuUsageRole] = "cpuUsage";
    roles[MemoryUsageRole] = "memoryUsage";
    roles[DiskUsageRole] = "diskUsage";
    roles[NetworkUsageRole] = "networkUsage";
    roles[ProcessCountRole] = "processCount";
    return roles;
}

QString UserManager::getUserName(int index) const
{
    if (index >= 0 && index < m_users.size())
        return m_users[index].username;
    return "";
}

int UserManager::getUserProcessCount(int index) const
{
    if (index >= 0 && index < m_users.size())
        return m_users[index].processes.size();
    return 0;
}

double UserManager::getUserCpuUsage(int index) const
{
    if (index >= 0 && index < m_users.size())
        return m_users[index].cpuUsage;
    return 0.0;
}

double UserManager::getUserMemoryUsage(int index) const
{
    if (index >= 0 && index < m_users.size())
        return m_users[index].memoryUsage;
    return 0.0;
}

double UserManager::getUserDiskUsage(int index) const
{
    if (index >= 0 && index < m_users.size())
        return m_users[index].diskUsage;
    return 0.0;
}

double UserManager::getUserNetworkUsage(int index) const
{
    if (index >= 0 && index < m_users.size())
        return m_users[index].networkUsage;
    return 0.0;
}

void UserManager::refreshUsers()
{
    readUserList();
    emit userListChanged();
}

void UserManager::readUserList()
{
    m_users.clear();

    // 读取 /etc/passwd 获取所有用户
    QFile passwd("/etc/passwd");
    if (!passwd.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    QTextStream in(&passwd);
    while (!in.atEnd()) {
        QString line = in.readLine();
        QStringList parts = line.split(":");
        if (parts.size() < 7)
            continue;

        QString username = parts[0];
        uid_t uid = parts[2].toUInt();

        // 跳过系统用户 (UID < 1000)
        if (uid < 1000)
            continue;

        UserInfo user;
        user.username = username;
        user.displayName = parts[4].isEmpty() ? username : parts[4].split(",")[0];
        user.isActive = false;

        // 检查用户是否登录
        QDir procDir("/proc");
        QStringList entries = procDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QString &entry : entries) {
            bool ok;
            int pid = entry.toInt(&ok);
            if (!ok) continue;

            QFile statusFile(QString("/proc/%1/status").arg(pid));
            if (statusFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
                QTextStream statusIn(&statusFile);
                while (!statusIn.atEnd()) {
                    QString statusLine = statusIn.readLine();
                    if (statusLine.startsWith("Uid:")) {
                        QStringList uidParts = statusLine.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
                        if (uidParts.size() >= 2 && uidParts[1].toUInt() == uid) {
                            user.isActive = true;
                            UserProcessInfo proc;
                            proc.pid = pid;
                            proc.name = getProcessName(pid);
                            user.processes.append(proc);
                        }
                        break;
                    }
                }
                statusFile.close();
            }
        }

        m_users.append(user);
    }
    passwd.close();

    // 计算每个用户的资源使用
    for (auto &user : m_users) {
        readUserProcesses(user);
    }
}

void UserManager::readUserProcesses(UserInfo &user)
{
    user.cpuUsage = 0.0;
    user.memoryUsage = 0.0;
    user.diskUsage = 0.0;
    user.networkUsage = 0.0;

    for (auto &proc : user.processes) {
        // 读取进程CPU使用率
        QFile statFile(QString("/proc/%1/stat").arg(proc.pid));
        if (statFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QString content = QString::fromUtf8(statFile.readAll());
            statFile.close();

            int startParen = content.lastIndexOf(')');
            if (startParen >= 0) {
                QString afterParen = content.mid(startParen + 2);
                QStringList fields = afterParen.split(' ');
                if (fields.size() >= 15) {
                    long long utime = fields[11].toLongLong();
                    long long stime = fields[12].toLongLong();
                    proc.cpuUsage = (utime + stime) / 100.0;
                    user.cpuUsage += proc.cpuUsage;
                }
            }
        }

        // 读取进程内存使用
        QFile statusFile(QString("/proc/%1/status").arg(proc.pid));
        if (statusFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream in(&statusFile);
            while (!in.atEnd()) {
                QString line = in.readLine();
                if (line.startsWith("VmRSS:")) {
                    QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
                    if (parts.size() >= 2) {
                        proc.memoryUsage = parts[1].toDouble();
                        user.memoryUsage += proc.memoryUsage;
                    }
                    break;
                }
            }
            statusFile.close();
        }
    }
}
