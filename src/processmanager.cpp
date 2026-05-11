#include "processmanager.h"
#include <QDir>
#include <QFileInfo>
#include <QDebug>
#include <QProcess>
#include <QStandardPaths>
#include <QTextStream>
#include <QFile>
#include <QDirIterator>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <cmath>
#include <pwd.h>
#include <unistd.h>
#include <grp.h>
#include <sys/types.h>

// 获取当前登录用户名
static QString currentUserName()
{
    struct passwd pwd;
    struct passwd *result = nullptr;
    char buf[4096];
    uid_t uid = getuid();
    int ret = getpwuid_r(uid, &pwd, buf, sizeof(buf), &result);
    if (ret == 0 && result != nullptr) {
        return QString::fromUtf8(result->pw_name);
    }
    return "root";
}

ProcessManager::ProcessManager(QObject *parent)
    : QAbstractListModel(parent)
{
    m_refreshTimer = new QTimer(this);
    m_refreshTimer->setInterval(3000);
    connect(m_refreshTimer, &QTimer::timeout, this, &ProcessManager::refreshProcessList);
    m_refreshTimer->start();

    QTimer::singleShot(100, this, &ProcessManager::refreshProcessList);
}

ProcessManager::~ProcessManager()
{
}

int ProcessManager::rowCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)
    return m_processes.size();
}

QVariant ProcessManager::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_processes.size())
        return QVariant();

    const ProcessInfo &info = m_processes.at(index.row());

    switch (role) {
    case PidRole: return info.pid;
    case NameRole: return info.name;
    case DisplayNameRole: return info.displayName;
    case IconPathRole: return info.iconPath;
    case StatusRole: return info.status;
    case UserRole: return info.user;
    case CpuUsageRole: return info.cpuUsage;
    case MemoryUsageRole: return info.memoryUsage;
    case DiskReadSpeedRole: return info.diskReadSpeed;
    case DiskWriteSpeedRole: return info.diskWriteSpeed;
    case NetworkDownloadSpeedRole: return info.networkDownloadSpeed;
    case NetworkUploadSpeedRole: return info.networkUploadSpeed;
    case IsUserProcessRole: return info.isUserProcess;
    case MemoryBytesRole: return static_cast<qlonglong>(info.memoryBytes);
    case ThreadCountRole: return info.threadCount;
    case HandleCountRole: return info.handleCount;
    case UptimeRole: return static_cast<qlonglong>(info.uptime);
    default: return QVariant();
    }
}

QHash<int, QByteArray> ProcessManager::roleNames() const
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

void ProcessManager::killProcess(int pid)
{
    QProcess::startDetached("kill", QStringList() << "-9" << QString::number(pid));
}

QString ProcessManager::getProcessIcon(int pid)
{
    QString name = getProcessName(pid);
    return findProcessIcon(name);
}

void ProcessManager::refreshProcessList()
{
    readProcStats();
    readProcMemInfo();
    readProcDiskStats();
    readProcNetStats();

    // 使用 ps 命令一次性获取所有进程信息（大幅减少文件 I/O）
    // 格式: pid,user,state,%cpu,rss,args
    QProcess psProcess;
    psProcess.start("ps", QStringList() << "-eo" << "pid,user,s,%cpu,rss,args" << "--no-headers" << "--sort=-%cpu");
    if (!psProcess.waitForFinished(3000)) {
        return;
    }

    QString output = QString::fromUtf8(psProcess.readAllStandardOutput());
    QStringList lines = output.split('\n', Qt::SkipEmptyParts);

    // 缓存当前用户名
    static QString currentUser = currentUserName();

    // 缓存图标查找结果，避免重复搜索
    static QHash<QString, QString> iconCache;

    QList<ProcessInfo> newProcesses;
    m_totalThreadCount = 0;
    m_totalHandleCount = 0;

    for (const QString &line : lines) {
        QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        if (parts.size() < 5)
            continue;

        int pid = parts[0].toInt();
        if (pid <= 0)
            continue;

        ProcessInfo info;
        info.pid = pid;
        info.user = parts[1];
        // 将 ps 输出的单字符状态码映射为完整状态字符串
        {
            QString s = parts[2];
            if (s == "R") info.status = "Running";
            else if (s == "S") info.status = "Sleeping";
            else if (s == "D") info.status = "DiskSleep";
            else if (s == "Z") info.status = "Zombie";
            else if (s == "T" || s == "t") info.status = "Stopped";
            else if (s == "X") info.status = "Dead";
            else if (s == "I") info.status = "Running";
            else info.status = s;
        }
        info.cpuUsage = parts[3].toDouble();

        // 从 args 提取进程名（第一个参数）
        QString args = parts.mid(5).join(' ');
        QString cmdPath = parts[5];
        info.name = QFileInfo(cmdPath).fileName();
        if (info.name.isEmpty()) {
            info.name = getProcessName(pid);
        }
        info.displayName = info.name;

        // 判断是否为当前登录用户的进程
        info.isUserProcess = (info.user == currentUser);

        // 从 ps 获取 RSS（KB），转换为字节
        long rssKb = parts[4].toLong();
        info.memoryBytes = rssKb * 1024;
        info.memoryUsage = calculateMemoryUsage(info.memoryBytes);

        // 从 /proc/pid/stat 获取 CPU 时间（仅对 CPU > 0 的进程）
        if (info.cpuUsage > 0.01) {
            QFile statFile(QString("/proc/%1/stat").arg(pid));
            if (statFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
                QString content = QString::fromUtf8(statFile.readAll());
                statFile.close();
                int startParen = content.lastIndexOf(')');
                if (startParen >= 0) {
                    QString afterParen = content.mid(startParen + 2);
                    QStringList statFields = afterParen.split(' ');
                    if (statFields.size() >= 20) {
                        long long utime = statFields[11].toLongLong();
                        long long stime = statFields[12].toLongLong();
                        long long totalTime = utime + stime;

                        if (m_prevCpuTimes.contains(pid)) {
                            auto prev = m_prevCpuTimes[pid];
                            long long timeDiff = totalTime - prev.first;
                            long long totalDiff = m_prevTotalCpuTime - prev.second;
                            if (totalDiff > 0) {
                                double usage = 100.0 * timeDiff / totalDiff;
                                if (usage < 0) usage = 0;
                                if (usage > 100 * sysconf(_SC_NPROCESSORS_ONLN))
                                    usage = 100 * sysconf(_SC_NPROCESSORS_ONLN);
                                info.cpuUsage = usage;
                            }
                        }
                        m_prevCpuTimes[pid] = qMakePair(totalTime, m_prevTotalCpuTime);

                        // 获取线程数
                        if (statFields.size() >= 20) {
                            info.threadCount = statFields[17].toInt();
                            m_totalThreadCount += info.threadCount;
                        }

                        // 获取启动时间
                        long long starttime = statFields[19].toLongLong();
                        QFile uptimeFile("/proc/uptime");
                        if (uptimeFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
                            QString uptimeContent = QString::fromUtf8(uptimeFile.readAll());
                            uptimeFile.close();
                            double systemUptime = uptimeContent.split(' ')[0].toDouble();
                            long long hertz = sysconf(_SC_CLK_TCK);
                            info.uptime = static_cast<long long>(systemUptime) - starttime / hertz;
                        }
                    }
                }
            }
        }

        // 获取图标（使用缓存）
        if (iconCache.contains(info.name)) {
            info.iconPath = iconCache[info.name];
        } else {
            info.iconPath = findProcessIcon(info.name);
            iconCache[info.name] = info.iconPath;
        }

        // 获取磁盘 I/O（从 /proc/PID/io）
        {
            QFile ioFile(QString("/proc/%1/io").arg(pid));
            if (ioFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
                QTextStream ioIn(&ioFile);
                long long readBytes = 0, writeBytes = 0;
                while (!ioIn.atEnd()) {
                    QString line = ioIn.readLine();
                    if (line.startsWith("read_bytes:")) {
                        readBytes = line.mid(11).trimmed().toLongLong();
                    } else if (line.startsWith("write_bytes:")) {
                        writeBytes = line.mid(12).trimmed().toLongLong();
                    }
                }
                ioFile.close();

                // 计算磁盘读写速度（与上次的差值 / 刷新间隔）
                if (m_prevDiskIO.contains(pid)) {
                    auto prev = m_prevDiskIO[pid];
                    info.diskReadSpeed = (readBytes - prev.first) / 2.0;
                    info.diskWriteSpeed = (writeBytes - prev.second) / 2.0;
                    if (info.diskReadSpeed < 0) info.diskReadSpeed = 0;
                    if (info.diskWriteSpeed < 0) info.diskWriteSpeed = 0;
                }
                m_prevDiskIO[pid] = qMakePair(readBytes, writeBytes);
            }
        }

        // 获取网络 I/O - 通过统计进程的 socket 文件描述符数量来估算网络活动
        // Linux 不直接提供按进程的网络流量统计，这里统计 socket 连接数作为网络活动指标
        {
            int socketCount = 0;
            QDir fdDir(QString("/proc/%1/fd").arg(pid));
            if (fdDir.exists()) {
                QStringList entries = fdDir.entryList(QDir::AllEntries | QDir::NoDotAndDotDot);
                for (const QString &entry : entries) {
                    QString link = fdDir.absoluteFilePath(entry);
                    QString target = QFile::symLinkTarget(link);
                    if (target.contains("socket:") || target.contains("[0000]")) {
                        socketCount++;
                    }
                }
            }

            // 使用 socket 数量作为网络活动的估算值
            // 每个 socket 分配一个基础流量值，再根据系统总网络流量按比例分配
            if (m_prevNetIO.contains(pid)) {
                auto prev = m_prevNetIO[pid];
                int prevSocketCount = static_cast<int>(prev.first);
                if (socketCount > 0 || prevSocketCount > 0) {
                    // 根据 socket 数量变化估算网络流量
                    // 使用 socket 数量作为网络活动指标（B/s）
                    double socketActivity = qAbs(socketCount - prevSocketCount);
                    info.networkDownloadSpeed = socketActivity * 1024.0; // 每个 socket 变化估算 1KB/s
                    info.networkUploadSpeed = socketActivity * 512.0;
                }
            }
            m_prevNetIO[pid] = qMakePair((long long)socketCount, (long long)0);
        }

        // 获取句柄数（仅对用户进程或高 CPU 进程）
        if (info.isUserProcess || info.cpuUsage > 1.0) {
            QDir fdDir(QString("/proc/%1/fd").arg(pid));
            if (fdDir.exists()) {
                info.handleCount = fdDir.entryList(QDir::AllEntries | QDir::NoDotAndDotDot).size();
                m_totalHandleCount += info.handleCount;
            }
        }

        newProcesses.append(info);
    }

    // 排序：用户进程优先，然后按CPU占用排序
    std::sort(newProcesses.begin(), newProcesses.end(),
              [](const ProcessInfo &a, const ProcessInfo &b) {
                  if (a.isUserProcess != b.isUserProcess)
                      return a.isUserProcess > b.isUserProcess;
                  return a.cpuUsage > b.cpuUsage;
              });

    beginResetModel();
    m_processes = newProcesses;
    endResetModel();

    emit processListChanged();
}

void ProcessManager::sortByColumn(const QString &column, bool ascending)
{
    std::sort(m_processes.begin(), m_processes.end(),
              [&](const ProcessInfo &a, const ProcessInfo &b) {
                  // 用户进程始终优先显示
                  if (a.isUserProcess != b.isUserProcess)
                      return a.isUserProcess > b.isUserProcess;

                  int cmp = 0;
                  if (column == "name") {
                      cmp = QString::localeAwareCompare(a.displayName.toLower(), b.displayName.toLower());
                  } else if (column == "status") {
                      cmp = QString::localeAwareCompare(a.status, b.status);
                  } else if (column == "cpu") {
                      if (a.cpuUsage < b.cpuUsage) cmp = -1;
                      else if (a.cpuUsage > b.cpuUsage) cmp = 1;
                  } else if (column == "memory") {
                      if (a.memoryUsage < b.memoryUsage) cmp = -1;
                      else if (a.memoryUsage > b.memoryUsage) cmp = 1;
                  } else if (column == "disk") {
                      if (a.diskReadSpeed < b.diskReadSpeed) cmp = -1;
                      else if (a.diskReadSpeed > b.diskReadSpeed) cmp = 1;
                  } else if (column == "network") {
                      if (a.networkDownloadSpeed < b.networkDownloadSpeed) cmp = -1;
                      else if (a.networkDownloadSpeed > b.networkDownloadSpeed) cmp = 1;
                  } else if (column == "pid") {
                      if (a.pid < b.pid) cmp = -1;
                      else if (a.pid > b.pid) cmp = 1;
                  } else if (column == "user") {
                      cmp = QString::localeAwareCompare(a.user, b.user);
                  } else if (column == "threads") {
                      if (a.threadCount < b.threadCount) cmp = -1;
                      else if (a.threadCount > b.threadCount) cmp = 1;
                  }

                  return ascending ? (cmp < 0) : (cmp > 0);
              });

    beginResetModel();
    endResetModel();
}

void ProcessManager::readProcStats()
{
    QFile file("/proc/stat");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    QTextStream in(&file);
    QString line = in.readLine();
    if (!line.startsWith("cpu "))
        return;

    QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    if (parts.size() < 5)
        return;

    long long user = parts[1].toLongLong();
    long long nice = parts[2].toLongLong();
    long long system = parts[3].toLongLong();
    long long idle = parts[4].toLongLong();
    long long iowait = parts.size() > 5 ? parts[5].toLongLong() : 0;
    long long irq = parts.size() > 6 ? parts[6].toLongLong() : 0;
    long long softirq = parts.size() > 7 ? parts[7].toLongLong() : 0;
    long long steal = parts.size() > 8 ? parts[8].toLongLong() : 0;

    long long totalCpuTime = user + nice + system + idle + iowait + irq + softirq + steal;

    if (m_prevTotalCpuTime > 0) {
        long long totalDiff = totalCpuTime - m_prevTotalCpuTime;
        long long idleDiff = idle - m_prevTotalCpuIdle;

        if (totalDiff > 0) {
            m_totalCpuUsage = 100.0 * (1.0 - (double)idleDiff / totalDiff);
            if (m_totalCpuUsage < 0) m_totalCpuUsage = 0;
            if (m_totalCpuUsage > 100) m_totalCpuUsage = 100;
        }
    }

    m_prevTotalCpuTime = totalCpuTime;
    m_prevTotalCpuIdle = idle;

    file.close();
    emit totalCpuUsageChanged();
}

void ProcessManager::readProcMemInfo()
{
    QFile file("/proc/meminfo");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    QTextStream in(&file);
    while (!in.atEnd()) {
        QString line = in.readLine();
        if (line.startsWith("MemTotal:")) {
            QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
            if (parts.size() >= 2)
                m_totalMemory = parts[1].toLong() * 1024;
        } else if (line.startsWith("MemAvailable:")) {
            QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
            if (parts.size() >= 2)
                m_availableMemory = parts[1].toLong() * 1024;
        }
    }
    file.close();

    if (m_totalMemory > 0) {
        m_totalMemoryUsage = 100.0 * (1.0 - (double)m_availableMemory / m_totalMemory);
    }
    emit totalMemoryUsageChanged();
}

void ProcessManager::readProcDiskStats()
{
    QFile file("/proc/diskstats");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    QTextStream in(&file);
    long long totalRead = 0;
    long long totalWrite = 0;

    while (!in.atEnd()) {
        QString line = in.readLine();
        QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        if (parts.size() < 14)
            continue;

        QString name = parts[2];
        if (!name.startsWith("sd") && !name.startsWith("nvme") && !name.startsWith("vd") && !name.startsWith("mmcblk"))
            continue;

        if (name[0] == 's' && name[1] == 'd' && name.length() > 2 && name[2].isDigit())
            continue;
        if (name.startsWith("nvme") && name.contains('p'))
            continue;
        if (name.startsWith("vd") && name.length() > 2 && name[2].isDigit())
            continue;

        long long readSectors = parts[5].toLongLong();
        long long writeSectors = parts[9].toLongLong();

        totalRead += readSectors;
        totalWrite += writeSectors;
    }
    file.close();

    if (m_prevDiskStats.contains("total")) {
        auto prev = m_prevDiskStats["total"];
        long long readDiff = totalRead - prev.first;
        long long writeDiff = totalWrite - prev.second;

        m_totalDiskReadSpeed = readDiff * 512.0 / 2.0;
        m_totalDiskWriteSpeed = writeDiff * 512.0 / 2.0;
    }

    m_prevDiskStats["total"] = qMakePair(totalRead, totalWrite);
    emit totalDiskReadSpeedChanged();
    emit totalDiskWriteSpeedChanged();
}

void ProcessManager::readProcNetStats()
{
    QFile file("/proc/net/dev");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    QTextStream in(&file);
    in.readLine();
    in.readLine();

    long long totalRx = 0;
    long long totalTx = 0;

    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        if (parts.size() < 10)
            continue;

        QString iface = parts[0].replace(":", "");
        if (iface == "lo")
            continue;

        totalRx += parts[1].toLongLong();
        totalTx += parts[9].toLongLong();
    }
    file.close();

    if (m_prevNetStats.contains("total")) {
        auto prev = m_prevNetStats["total"];
        long long rxDiff = totalRx - prev.first;
        long long txDiff = totalTx - prev.second;

        m_totalNetworkDownloadSpeed = rxDiff / 2.0;
        m_totalNetworkUploadSpeed = txDiff / 2.0;
    }

    m_prevNetStats["total"] = qMakePair(totalRx, totalTx);
    emit totalNetworkDownloadSpeedChanged();
    emit totalNetworkUploadSpeedChanged();
}

QString ProcessManager::getProcessName(int pid)
{
    QFile file(QString("/proc/%1/comm").arg(pid));
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString name = QString::fromUtf8(file.readAll()).trimmed();
        file.close();
        return name;
    }
    return QString::number(pid);
}

QString ProcessManager::getProcessStatus(int pid)
{
    QFile file(QString("/proc/%1/status").arg(pid));
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        while (!in.atEnd()) {
            QString line = in.readLine();
            if (line.startsWith("State:")) {
                QString state = line.mid(6).trimmed();
                file.close();
                // 取第一个字符作为状态
                QChar s = state.at(0);
                if (s == 'R') return "Running";
                if (s == 'S') return "Sleeping";
                if (s == 'D') return "Sleeping";
                if (s == 'Z') return "Zombie";
                if (s == 'T') return "Stopped";
                if (s == 't') return "Stopped";
                if (s == 'X') return "Dead";
                if (s == 'I') return "Running";
                return state;
            }
        }
        file.close();
    }
    return "Unknown";
}

QString ProcessManager::getProcessUser(int pid)
{
    QFile file(QString("/proc/%1/status").arg(pid));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return "unknown";

    QTextStream in(&file);
    uid_t uid = -1;
    while (!in.atEnd()) {
        QString line = in.readLine();
        if (line.startsWith("Uid:")) {
            QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
            if (parts.size() >= 2) {
                uid = parts[1].toUInt();
            }
            break;
        }
    }
    file.close();

    if (uid == (uid_t)-1)
        return "unknown";

    // 方法1: 使用 getpwuid_r
    struct passwd pwd;
    struct passwd *result = nullptr;
    char buf[4096];
    int ret = getpwuid_r(uid, &pwd, buf, sizeof(buf), &result);
    if (ret == 0 && result != nullptr) {
        return QString::fromUtf8(result->pw_name);
    }

    // 方法2: 直接读取 /etc/passwd
    QFile passwdFile("/etc/passwd");
    if (passwdFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream pwIn(&passwdFile);
        while (!pwIn.atEnd()) {
            QString line = pwIn.readLine();
            QStringList parts = line.split(":");
            if (parts.size() >= 3 && parts[2].toUInt() == uid) {
                passwdFile.close();
                return parts[0];
            }
        }
        passwdFile.close();
    }

    return QString::number(uid);
}

long long ProcessManager::getProcessUptime(int pid)
{
    QFile file(QString("/proc/%1/stat").arg(pid));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return 0;

    QString content = QString::fromUtf8(file.readAll());
    file.close();

    int startParen = content.lastIndexOf(')');
    if (startParen < 0) return 0;

    QString afterParen = content.mid(startParen + 2);
    QStringList fields = afterParen.split(' ');

    if (fields.size() < 20) return 0;

    long long starttime = fields[19].toLongLong();

    QFile uptimeFile("/proc/uptime");
    if (!uptimeFile.open(QIODevice::ReadOnly | QIODevice::Text))
        return 0;

    QString uptimeContent = QString::fromUtf8(uptimeFile.readAll());
    uptimeFile.close();

    double systemUptime = uptimeContent.split(' ')[0].toDouble();
    long long hertz = sysconf(_SC_CLK_TCK);

    return static_cast<long long>(systemUptime) - starttime / hertz;
}

int ProcessManager::getProcessThreadCount(int pid)
{
    QFile file(QString("/proc/%1/status").arg(pid));
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        while (!in.atEnd()) {
            QString line = in.readLine();
            if (line.startsWith("Threads:")) {
                int count = line.mid(8).trimmed().toInt();
                file.close();
                return count;
            }
        }
        file.close();
    }
    return 0;
}

int ProcessManager::getProcessHandleCount(int pid)
{
    QDir fdDir(QString("/proc/%1/fd").arg(pid));
    if (fdDir.exists()) {
        return fdDir.entryList(QDir::AllEntries | QDir::NoDotAndDotDot).size();
    }
    return 0;
}

long ProcessManager::getProcessMemoryBytes(int pid)
{
    QFile file(QString("/proc/%1/status").arg(pid));
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        while (!in.atEnd()) {
            QString line = in.readLine();
            if (line.startsWith("VmRSS:")) {
                QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
                if (parts.size() >= 2) {
                    long kb = parts[1].toLong();
                    file.close();
                    return kb * 1024;
                }
            }
        }
        file.close();
    }
    return 0;
}

double ProcessManager::calculateCpuUsage(int pid)
{
    QFile file(QString("/proc/%1/stat").arg(pid));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return 0.0;

    QString content = QString::fromUtf8(file.readAll());
    file.close();

    int startParen = content.lastIndexOf(')');
    if (startParen < 0) return 0.0;

    QString afterParen = content.mid(startParen + 2);
    QStringList fields = afterParen.split(' ');

    if (fields.size() < 15) return 0.0;

    long long utime = fields[11].toLongLong();
    long long stime = fields[12].toLongLong();
    long long cutime = fields[13].toLongLong();
    long long cstime = fields[14].toLongLong();

    long long totalTime = utime + stime + cutime + cstime;

    if (m_prevCpuTimes.contains(pid)) {
        auto prev = m_prevCpuTimes[pid];
        long long timeDiff = totalTime - prev.first;
        long long totalDiff = m_prevTotalCpuTime - prev.second;

        if (totalDiff > 0) {
            double usage = 100.0 * timeDiff / totalDiff;
            if (usage < 0) usage = 0;
            if (usage > 100 * sysconf(_SC_NPROCESSORS_ONLN)) usage = 100 * sysconf(_SC_NPROCESSORS_ONLN);
            m_prevCpuTimes[pid] = qMakePair(totalTime, m_prevTotalCpuTime);
            return usage;
        }
    }

    m_prevCpuTimes[pid] = qMakePair(totalTime, m_prevTotalCpuTime);
    return 0.0;
}

double ProcessManager::calculateMemoryUsage(long memBytes)
{
    if (m_totalMemory > 0) {
        return 100.0 * memBytes / m_totalMemory;
    }
    return 0.0;
}

QString ProcessManager::findProcessIconFromCmdline(const QString &cmdline)
{
    // 从命令行提取可执行文件路径
    QString exePath = cmdline.split(' ').first();

    // 如果是绝对路径，直接使用
    if (exePath.startsWith('/')) {
        // 尝试查找对应的 .desktop 文件
        QString desktopName = QFileInfo(exePath).baseName().toLower();

        // 搜索所有 applications 目录下的 .desktop 文件
        QStringList desktopDirs = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
        for (const QString &dir : desktopDirs) {
            QDir appDir(dir);
            QStringList desktopFiles = appDir.entryList({"*.desktop"}, QDir::Files);
            for (const QString &df : desktopFiles) {
                QString path = appDir.absoluteFilePath(df);
                QFile file(path);
                if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
                    QTextStream in(&file);
                    bool foundExec = false;
                    QString iconName;
                    while (!in.atEnd()) {
                        QString line = in.readLine();
                        if (line.startsWith("Exec=")) {
                            QString exec = line.mid(5).trimmed();
                            // 检查 Exec 行是否包含我们的可执行文件路径
                            if (exec.contains(desktopName) || exec.contains(exePath)) {
                                foundExec = true;
                            }
                        }
                        if (line.startsWith("Icon=")) {
                            iconName = line.mid(5).trimmed();
                        }
                    }
                    file.close();
                    if (foundExec && !iconName.isEmpty()) {
                        // 检查图标文件是否存在
                        QString iconPath = QStandardPaths::locate(QStandardPaths::GenericDataLocation,
                                                                   QString("icons/hicolor/48x48/apps/%1.png").arg(iconName));
                        if (!iconPath.isEmpty())
                            return QString("file://%1").arg(iconPath);

                        iconPath = QStandardPaths::locate(QStandardPaths::GenericDataLocation,
                                                           QString("icons/hicolor/scalable/apps/%1.svg").arg(iconName));
                        if (!iconPath.isEmpty())
                            return QString("file://%1").arg(iconPath);

                        // 如果图标文件不存在，返回空
                        return "";
                    }
                }
            }
        }
    }

    return "";
}

QString ProcessManager::findProcessIcon(const QString &name)
{
    QString iconName = name.toLower();
    if (iconName.endsWith(".bin")) iconName.chop(4);

    // 常见应用的图标映射
    QHash<QString, QString> iconMap = {
        {"systemd", "system"},
        {"Xorg", "xorg"},
        {"kwin_wayland", "kwin"},
        {"plasmashell", "plasma"},
        {"firefox", "firefox"},
        {"chrome", "google-chrome"},
        {"chromium", "chromium-browser"},
        {"code", "code"},
        {"code-oss", "code"},
        {"gnome-terminal", "org.gnome.Terminal"},
        {"konsole", "konsole"},
        {"alacritty", "Alacritty"},
        {"kitty", "kitty"},
        {"nautilus", "org.gnome.Nautilus"},
        {"dolphin", "dolphin"},
        {"thunar", "Thunar"},
        {"gimp", "gimp"},
        {"libreoffice", "libreoffice"},
        {"vlc", "vlc"},
        {"mpv", "mpv"},
        {"spotify", "spotify-client"},
        {"telegram", "telegram"},
        {"discord", "discord"},
        {"slack", "slack"},
        {"thunderbird", "thunderbird"},
        {"evince", "evince"},
        {"gparted", "gparted"},
        {"virt-manager", "virt-manager"},
        {"gnome-calculator", "org.gnome.Calculator"},
        {"kcalc", "kcalc"},
        {"gnome-software", "org.gnome.Software"},
        {"gnome-system-monitor", "org.gnome.SystemMonitor"},
        {"ksysguard", "ksysguard"},
        {"taskmanager", "utilities-system-monitor"},
        {"fishui", "cutefish"},
        {"cutefish-dock", "cutefish-dock"},
        {"cutefish-launcher", "cutefish-launcher"},
        {"cutefish-settings", "cutefish-settings"},
        {"cutefish-filemanager", "cutefish-filemanager"},
        {"cutefish-terminal", "cutefish-terminal"},
        {"cutefish-screenlocker", "cutefish-screenlocker"},
        {"cutefish-statusbar", "cutefish-statusbar"},
        {"cutefish-screenshot", "cutefish-screenshot"},
        {"cutefish-calculator", "cutefish-calculator"},
        {"cutefish-texteditor", "cutefish-texteditor"},
        {"cutefish-videoplayer", "cutefish-videoplayer"},
    };

    // 辅助 lambda：将图标名称解析为 file:// 路径
    // 使用直接文件路径查找，避免 QStandardPaths 在普通用户下找不到系统图标
    auto resolveIconPath = [](const QString &iconName) -> QString {
        // 如果已经是 file:// 路径，直接返回
        if (iconName.startsWith("file://"))
            return iconName;

        // 要搜索的图标目录列表（按优先级排序）
        QStringList searchDirs = {
            "/usr/share/icons/hicolor/scalable/apps",
            "/usr/share/icons/hicolor/48x48/apps",
            "/usr/share/icons/hicolor/64x64/apps",
            "/usr/share/icons/hicolor/32x32/apps",
            "/usr/share/icons/hicolor/128x128/apps",
            "/usr/share/icons/hicolor/256x256/apps",
            "/usr/share/pixmaps",
            "/usr/local/share/icons/hicolor/scalable/apps",
            "/usr/local/share/pixmaps",
        };

        // 要尝试的文件扩展名
        QStringList extensions = {".svg", ".png", ".xpm"};

        for (const QString &dir : searchDirs) {
            for (const QString &ext : extensions) {
                QString iconPath = dir + "/" + iconName + ext;
                if (QFile::exists(iconPath))
                    return QString("file://%1").arg(iconPath);
            }
        }

        // 递归搜索 /usr/share/icons 下所有子目录
        QDirIterator it("/usr/share/icons",
                        QStringList() << iconName + ".png" << iconName + ".svg" << iconName + ".xpm",
                        QDir::Files, QDirIterator::Subdirectories);
        if (it.hasNext()) {
            return QString("file://%1").arg(it.next());
        }

        return "";
    };

    // 从 iconMap 查找
    if (iconMap.contains(iconName)) {
        QString mappedIcon = iconMap[iconName];
        QString resolved = resolveIconPath(mappedIcon);
        if (!resolved.isEmpty())
            return resolved;
        // 如果找不到图标文件，返回空
        return "";
    }

    // 尝试直接使用进程名查找图标文件
    {
        QString resolved = resolveIconPath(iconName);
        if (!resolved.isEmpty())
            return resolved;
    }

    // 尝试查找 .desktop 文件获取图标
    QString desktopFile = QStandardPaths::locate(QStandardPaths::ApplicationsLocation,
                                                  QString("%1.desktop").arg(iconName));
    if (!desktopFile.isEmpty()) {
        QFile file(desktopFile);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream in(&file);
            while (!in.atEnd()) {
                QString line = in.readLine();
                if (line.startsWith("Icon=")) {
                    QString icon = line.mid(5).trimmed();
                    file.close();
                    QString resolved = resolveIconPath(icon);
                    if (!resolved.isEmpty())
                        return resolved;
                    return "";
                }
            }
            file.close();
        }
    }

    return "";
}
