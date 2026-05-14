#include "taskmanagerdaemon.h"
#include <QDBusConnection>
#include <QDBusError>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QTextStream>
#include <QStorageInfo>
#include <QFileInfo>
#include <QProcess>
#include <QDebug>
#include <QDirIterator>
#include <QStandardPaths>
#include <cmath>
#include <pwd.h>
#include <unistd.h>

// 辅助函数：安全读取 /proc 文件的所有行（/proc 虚拟文件系统 size=0，atEnd() 会立即返回 true）
static QStringList readProcFileLines(const QString &path) {
    QFile file(path);
    QStringList lines;
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QByteArray data = file.readAll();
        file.close();
        if (!data.isEmpty()) {
            QTextStream in(&data, QIODevice::ReadOnly);
            while (!in.atEnd()) {
                lines.append(in.readLine());
            }
        }
    }
    return lines;
}

TaskManagerDaemon::TaskManagerDaemon(QObject *parent)
    : QObject(parent)
{
    // 获取 CPU 核心数
    m_cpuCoreCount = sysconf(_SC_NPROCESSORS_CONF);
    if (m_cpuCoreCount < 1) m_cpuCoreCount = 1;

    // 初始化历史数据列表（保留60个点）
    m_cpuHistory.reserve(60);
    m_memoryHistory.reserve(60);
    m_diskHistory.reserve(60);
    m_networkHistory.reserve(60);
    m_gpuHistory.reserve(60);

    // 初始化每个核心的 CPU 时间
    m_prevPerCpuTimes.resize(m_cpuCoreCount);

    // 创建定时器，每1秒刷新一次
    m_refreshTimer = new QTimer(this);
    connect(m_refreshTimer, &QTimer::timeout, this, &TaskManagerDaemon::refreshAll);
    m_refreshTimer->start(1000);

    // 立即刷新一次
    refreshAll();
}

TaskManagerDaemon::~TaskManagerDaemon()
{
}

bool TaskManagerDaemon::registerService()
{
    QDBusConnection bus = QDBusConnection::systemBus();

    if (!bus.registerService("com.cutefishos.TaskManagerDaemon")) {
        qWarning() << "Failed to register D-Bus service:" << bus.lastError().message();
        return false;
    }

    if (!bus.registerObject("/com/cutefishos/TaskManagerDaemon",
                            this,
                            QDBusConnection::ExportAllSlots |
                            QDBusConnection::ExportAllSignals)) {
        qWarning() << "Failed to register D-Bus object:" << bus.lastError().message();
        return false;
    }

    qInfo() << "TaskManagerDaemon registered on system bus";
    return true;
}

// ============ 数据刷新 ============

void TaskManagerDaemon::refreshAll()
{
    // 先读取系统总量信息，再读取进程信息
    readProcMemInfo();
    readProcDiskStats();
    readProcNetStats();
    readProcStats();

    // 获取进程列表
    QList<ProcessInfo> newProcesses;
    m_totalThreadCount = 0;
    m_totalHandleCount = 0;

    // 使用 ps 命令获取进程列表（使用 rss 列获取内存，comm 列获取进程名）
    // CPU 占用使用 /proc/[pid]/stat 手动计算瞬时值，避免 ps 的 %cpu 是生命周期平均值
    QProcess psProcess;
    psProcess.start("ps", QStringList()
        << "-eo" << "pid,user,s,rss,comm"
        << "--no-headers"
        << "--sort=-pid");
    psProcess.waitForFinished(5000);
    QString psOutput = QString::fromUtf8(psProcess.readAllStandardOutput());

    // 记录日志以便调试
    QStringList psLines = psOutput.split('\n', Qt::SkipEmptyParts);
    qInfo() << "ps output lines:" << psLines.size();
    if (psLines.size() > 0) {
        qInfo() << "first ps line:" << psLines.first();
    }

    // 缓存图标查找结果，避免对同名进程重复搜索文件系统
    static QHash<QString, QString> iconCache;

    // 智能判断：只对 CPU > 0.1% 或内存 RSS > 10MB 的进程读取详细信息
    // 这样既不会漏掉高占用进程，又避免遍历大量空闲进程的 /proc 文件
    int detailProcessCount = 0;
    const int MAX_DETAIL_PROCESSES = 100; // 最多读取100个进程的详细信息

    for (const QString &line : psLines) {
        QString trimmed = line.trimmed();
        if (trimmed.isEmpty()) continue;

        // 使用 QRegularExpression 分割空白字符
        QStringList parts = trimmed.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        if (parts.size() < 5) {
            qWarning() << "ps line parse failed (need 5 fields, got" << parts.size() << "):" << trimmed;
            continue;
        }

        bool ok;
        int pid = parts[0].toInt(&ok);
        if (!ok) {
            qWarning() << "ps line parse failed: invalid pid" << parts[0];
            continue;
        }

        ProcessInfo info;
        info.pid = pid;
        info.user = parts[1];
        info.status = parts[2];

        // 使用 /proc/[pid]/stat 手动计算瞬时 CPU 占用
        info.cpuUsage = calculateCpuUsage(pid);

        // 使用 comm 列（第5列）作为进程名
        info.name = parts[4];
        if (info.name.isEmpty()) {
            info.name = getProcessName(pid);
        }
        info.displayName = info.name;

        // 判断是否为用户进程
        info.isUserProcess = (info.user != "root" && info.user != "daemon"
                              && info.user != "systemd" && info.user != "syslog"
                              && !info.user.startsWith("_"));

        // 智能判断是否需要读取详细信息：
        // 1. CPU > 0.1% 的进程
        // 2. 内存 RSS > 10MB 的进程（RSS 列是 kB）
        // 3. 用户进程优先读取详细信息
        // 4. 最多读取 MAX_DETAIL_PROCESSES 个
        long long rssBytes = parts[3].toLongLong() * 1024;
        bool needsDetails = (info.cpuUsage > 0.1 || rssBytes > 10 * 1024 * 1024 || info.isUserProcess);
        bool readDetails = needsDetails && (detailProcessCount < MAX_DETAIL_PROCESSES);

        if (readDetails) {
            detailProcessCount++;
            // 一次性读取 /proc/PID/status 获取内存、线程、状态等信息
            QStringList statusLines = readProcFileLines(QString("/proc/%1/status").arg(pid));
            for (const QString &statusLine : statusLines) {
                if (statusLine.startsWith("VmRSS:")) {
                    QStringList sp = statusLine.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
                    if (sp.size() >= 2) {
                        info.memoryBytes = sp[1].toLong() * 1024;
                    }
                } else if (statusLine.startsWith("Threads:")) {
                    info.threadCount = statusLine.mid(8).trimmed().toInt();
                    m_totalThreadCount += info.threadCount;
                }
            }
            info.memoryUsage = calculateMemoryUsage(info.memoryBytes);

            // 读取进程磁盘 I/O（需要 root 权限）
            long long readBytes = 0, writeBytes = 0;
            QStringList ioLines = readProcFileLines(QString("/proc/%1/io").arg(pid));
            for (const QString &ioLine : ioLines) {
                if (ioLine.startsWith("read_bytes:")) {
                    readBytes = ioLine.mid(11).trimmed().toLongLong();
                } else if (ioLine.startsWith("write_bytes:")) {
                    writeBytes = ioLine.mid(12).trimmed().toLongLong();
                }
            }
            // 总是保存 prev 值，即使为 0，这样后续才能计算速度
            if (m_prevDiskIO.contains(pid)) {
                auto prev = m_prevDiskIO[pid];
                info.diskReadSpeed = (readBytes - prev.first) / 1.0;
                info.diskWriteSpeed = (writeBytes - prev.second) / 1.0;
                if (info.diskReadSpeed < 0) info.diskReadSpeed = 0;
                if (info.diskWriteSpeed < 0) info.diskWriteSpeed = 0;
            }
            m_prevDiskIO[pid] = qMakePair(readBytes, writeBytes);

            // 获取句柄数（快速统计 fd 目录条目数）
            QDir fdDir(QString("/proc/%1/fd").arg(pid));
            if (fdDir.exists()) {
                info.handleCount = fdDir.entryList(QDir::AllEntries | QDir::NoDotAndDotDot).size();
                m_totalHandleCount += info.handleCount;
            }

            // 获取运行时间（从 /proc/PID/stat 读取）
            QFile statFile(QString("/proc/%1/stat").arg(pid));
            if (statFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
                QString statContent = QString::fromUtf8(statFile.readAll());
                statFile.close();
                int closeParen = statContent.lastIndexOf(')');
                if (closeParen >= 0) {
                    QString after = statContent.mid(closeParen + 2);
                    QStringList statFields = after.split(' ');
                    if (statFields.size() >= 20) {
                        long long starttime = statFields[19].toLongLong();
                        long hertz = sysconf(_SC_CLK_TCK);
                        if (hertz > 0) {
                            info.uptime = (long long)(m_systemUptime - (double)starttime / hertz);
                        }
                    }
                }
            }

            // 调用 readProcessDetails 获取网络数据
            readProcessDetails(info);
        } else {
            // 对于非详细进程，只保留基本数据
            // 内存从 ps 的 RSS 列获取（第4列）
            info.memoryBytes = parts[3].toLongLong() * 1024; // RSS 是 kB
            info.memoryUsage = calculateMemoryUsage(info.memoryBytes);
            info.diskReadSpeed = 0.0;
            info.diskWriteSpeed = 0.0;
            info.networkDownloadSpeed = 0.0;
            info.networkUploadSpeed = 0.0;
            info.threadCount = 0;
            info.handleCount = 0;
            info.uptime = 0;
        }

        // 从缓存查找图标，避免重复文件系统搜索
        if (iconCache.contains(info.name)) {
            info.iconPath = iconCache[info.name];
        } else {
            info.iconPath = findProcessIcon(info.name);
            iconCache[info.name] = info.iconPath;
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

    m_processes = newProcesses;

    // 更新历史数据
    appendHistory(m_cpuHistory, m_totalCpuUsage);
    appendHistory(m_memoryHistory, m_totalMemoryUsage);
    appendHistory(m_diskHistory, (m_totalDiskReadSpeed + m_totalDiskWriteSpeed) / (1024.0 * 1024.0));
    appendHistory(m_networkHistory, (m_totalNetworkDownloadSpeed + m_totalNetworkUploadSpeed) / (1024.0 * 1024.0));
    appendHistory(m_gpuHistory, m_gpuUsage);

    emit dataUpdated();
}

// ============ CPU 统计 ============

void TaskManagerDaemon::readProcStats()
{
    // 读取系统运行时间
    QFile uptimeFile("/proc/uptime");
    if (uptimeFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString uptimeStr = QString::fromUtf8(uptimeFile.readAll()).split(' ').first();
        uptimeFile.close();
        m_systemUptime = uptimeStr.toDouble();
    }

    QFile file("/proc/stat");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    QTextStream in(&file);
    int coreIndex = -1;

    // /proc files have size 0, so atEnd() returns true immediately.
    while (true) {
        QString line = in.readLine();
        if (line.isNull()) break;

        if (line.startsWith("cpu ")) {
            // 总 CPU
            QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
            if (parts.size() < 5) continue;

            long long user = parts[1].toLongLong();
            long long nice = parts[2].toLongLong();
            long long system = parts[3].toLongLong();
            long long idle = parts[4].toLongLong();
            long long iowait = parts.size() > 5 ? parts[5].toLongLong() : 0;
            long long irq = parts.size() > 6 ? parts[6].toLongLong() : 0;
            long long softirq = parts.size() > 7 ? parts[7].toLongLong() : 0;
            long long steal = parts.size() > 8 ? parts[8].toLongLong() : 0;

            long long totalCpuTime = user + nice + system + idle + iowait + irq + softirq + steal;
            long long totalCpuIdle = idle + iowait;

            if (m_prevTotalCpuTime > 0) {
                long long totalDiff = totalCpuTime - m_prevTotalCpuTime;
                long long idleDiff = totalCpuIdle - m_prevTotalCpuIdle;
                if (totalDiff > 0) {
                    m_totalCpuUsage = 100.0 * (1.0 - (double)idleDiff / totalDiff);
                }
            }

            m_prevTotalCpuTime = totalCpuTime;
            m_prevTotalCpuIdle = totalCpuIdle;

        } else if (line.startsWith("cpu") && line[3].isDigit()) {
            // 每个核心
            coreIndex++;
            if (coreIndex >= m_cpuCoreCount) continue;

            QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
            if (parts.size() < 5) continue;

            long long user = parts[1].toLongLong();
            long long nice = parts[2].toLongLong();
            long long system = parts[3].toLongLong();
            long long idle = parts[4].toLongLong();
            long long iowait = parts.size() > 5 ? parts[5].toLongLong() : 0;
            long long irq = parts.size() > 6 ? parts[6].toLongLong() : 0;
            long long softirq = parts.size() > 7 ? parts[7].toLongLong() : 0;
            long long steal = parts.size() > 8 ? parts[8].toLongLong() : 0;

            long long total = user + nice + system + idle + iowait + irq + softirq + steal;
            long long idleTotal = idle + iowait;

            if (m_prevPerCpuTimes[coreIndex].first > 0) {
                long long totalDiff = total - m_prevPerCpuTimes[coreIndex].first;
                long long idleDiff = idleTotal - m_prevPerCpuTimes[coreIndex].second;
                if (totalDiff > 0) {
                    double usage = 100.0 * (1.0 - (double)idleDiff / totalDiff);
                    if (coreIndex < m_perCpuUsage.size()) {
                        m_perCpuUsage[coreIndex] = usage;
                    } else {
                        m_perCpuUsage.append(usage);
                    }
                }
            } else {
                while (m_perCpuUsage.size() <= coreIndex) {
                    m_perCpuUsage.append(0.0);
                }
            }

            m_prevPerCpuTimes[coreIndex] = qMakePair(total, idleTotal);
        }
    }

    file.close();
}

// ============ 内存统计 ============

void TaskManagerDaemon::readProcMemInfo()
{
    QFile file("/proc/meminfo");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "readProcMemInfo: FAILED to open /proc/meminfo";
        return;
    }

    QTextStream in(&file);
    long totalMem = 0, availMem = 0;
    int lineCount = 0;
    // /proc files have size 0, so atEnd() returns true immediately.
    while (true) {
        QString line = in.readLine();
        if (line.isNull()) break;
        lineCount++;
        if (line.startsWith("MemTotal:")) {
            QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
            if (parts.size() >= 2) {
                totalMem = parts[1].toLong() * 1024; // kB -> bytes
            }
        } else if (line.startsWith("MemAvailable:")) {
            QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
            if (parts.size() >= 2) {
                availMem = parts[1].toLong() * 1024;
            }
        }
    }
    file.close();

    qInfo() << "readProcMemInfo: read" << lineCount << "lines, totalMem=" << totalMem << "availMem=" << availMem;

    if (totalMem > 0) {
        m_totalMemory = totalMem;
        m_availableMemory = availMem;
        m_totalMemoryUsage = 100.0 * (1.0 - (double)m_availableMemory / m_totalMemory);
        qInfo() << "readProcMemInfo: totalMemory=" << m_totalMemory << "availableMemory=" << m_availableMemory << "usage=" << m_totalMemoryUsage;
    } else {
        qWarning() << "readProcMemInfo: FAILED to read MemTotal!";
    }
}

// ============ 磁盘统计 ============

void TaskManagerDaemon::readProcDiskStats()
{
    QFile file("/proc/diskstats");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "readProcDiskStats: failed to open /proc/diskstats";
        return;
    }

    QTextStream in(&file);
    m_totalDiskReadSpeed = 0.0;
    m_totalDiskWriteSpeed = 0.0;
    m_diskInfos.clear();

    // /proc files have size 0, so atEnd() returns true immediately.
    while (true) {
        QString line = in.readLine();
        if (line.isNull()) break;
        QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        if (parts.size() < 14) continue;

        QString deviceName = parts[2];

        // 只关注物理磁盘 (sdX, nvmeXnY, vdX, mmcblkX)
        bool isPhysical = false;
        if (deviceName.startsWith("sd") || deviceName.startsWith("vd")) {
            isPhysical = deviceName.length() == 3 && deviceName[2].isLetter();
        } else if (deviceName.startsWith("nvme")) {
            isPhysical = deviceName.contains("n") && !deviceName.contains("p");
        } else if (deviceName.startsWith("mmcblk")) {
            isPhysical = !deviceName.contains("p");
        }

        if (!isPhysical) continue;

        long long sectorsRead = parts[5].toLongLong(); // 已读扇区数
        long long sectorsWritten = parts[9].toLongLong(); // 已写扇区数

        // 计算速度 (bytes/s)
        QString key = deviceName;
        double readSpeed = 0.0, writeSpeed = 0.0;
        if (m_prevDiskStats.contains(key)) {
            auto prev = m_prevDiskStats[key];
            long long sectorDiff = sectorsRead - prev.first;
            long long writeSectorDiff = sectorsWritten - prev.second;
            readSpeed = sectorDiff * 512.0 / 1.0; // 1秒间隔
            writeSpeed = writeSectorDiff * 512.0 / 1.0; // 1秒间隔
            m_totalDiskReadSpeed += readSpeed;
            m_totalDiskWriteSpeed += writeSpeed;
        }
        m_prevDiskStats[key] = qMakePair(sectorsRead, sectorsWritten);

        // 获取磁盘信息
        DiskInfo diskInfo;
        diskInfo.name = deviceName;

        // 通过 /proc/mounts 查找设备对应的挂载点
        // 对于 sda（物理磁盘），查找其分区（sda1, sda2等）的挂载点
        QString mountPoint;
        QStringList mountsLines = readProcFileLines("/proc/mounts");
        for (const QString &mountsLine : mountsLines) {
            QStringList mountsParts = mountsLine.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
            if (mountsParts.size() >= 2) {
                QString devPath = mountsParts[0];
                // 匹配 /dev/sda, /dev/sda1, /dev/nvme0n1p1 等
                // 对于物理磁盘（如sda），匹配其分区（如sda1, sda2）
                if (devPath.startsWith("/dev/" + deviceName)) {
                    mountPoint = mountsParts[1];
                    break;
                }
            }
        }

        if (!mountPoint.isEmpty()) {
            QStorageInfo storage(mountPoint);
            if (storage.isValid()) {
                diskInfo.mountPoint = storage.rootPath();
                diskInfo.totalBytes = storage.bytesTotal();
                diskInfo.usedBytes = storage.bytesTotal() - storage.bytesAvailable();
            }
        } else {
            // 如果通过 /proc/mounts 没找到，尝试直接使用 QStorageInfo
            const auto volumes = QStorageInfo::mountedVolumes();
            for (const QStorageInfo &vol : volumes) {
                if (vol.isValid() && vol.bytesTotal() > 0) {
                    QString dev = vol.device();
                    if (dev.startsWith("/dev/" + deviceName)) {
                        diskInfo.mountPoint = vol.rootPath();
                        diskInfo.totalBytes = vol.bytesTotal();
                        diskInfo.usedBytes = vol.bytesTotal() - vol.bytesAvailable();
                        break;
                    }
                }
            }
        }

        diskInfo.readSpeed = readSpeed;
        diskInfo.writeSpeed = writeSpeed;
        m_diskInfos.append(diskInfo);
    }

    file.close();

    qInfo() << "readProcDiskStats: found" << m_diskInfos.size() << "disks,"
            << "totalReadSpeed=" << m_totalDiskReadSpeed
            << "totalWriteSpeed=" << m_totalDiskWriteSpeed;
    for (const auto &d : m_diskInfos) {
        qInfo() << "  disk:" << d.name << "read=" << d.readSpeed << "write=" << d.writeSpeed;
    }
}

// ============ 网络统计 ============

void TaskManagerDaemon::readProcNetStats()
{
    QFile file("/proc/net/dev");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "readProcNetStats: failed to open /proc/net/dev";
        return;
    }

    QTextStream in(&file);
    m_totalNetworkDownloadSpeed = 0.0;
    m_totalNetworkUploadSpeed = 0.0;
    m_netInfos.clear();

    // 跳过前两行标题
    in.readLine();
    in.readLine();

    // /proc files have size 0, so atEnd() returns true immediately.
    while (true) {
        QString line = in.readLine();
        if (line.isNull()) break;
        line = line.trimmed();
        if (line.isEmpty()) continue;

        // 格式: interface: bytes packets errs drop ...
        int colonPos = line.indexOf(':');
        if (colonPos < 0) continue;

        QString iface = line.left(colonPos).trimmed();
        QString rest = line.mid(colonPos + 1).trimmed();
        QStringList parts = rest.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);

        if (parts.size() < 10) continue;

        // 跳过回环接口
        if (iface == "lo") continue;

        long long rxBytes = parts[0].toLongLong();
        long long txBytes = parts[8].toLongLong();

        // 计算速度 (1秒间隔)
        double ifaceDownloadSpeed = 0.0, ifaceUploadSpeed = 0.0;
        if (m_prevNetStats.contains(iface)) {
            auto prev = m_prevNetStats[iface];
            long long rxDiff = rxBytes - prev.first;
            long long txDiff = txBytes - prev.second;
            ifaceDownloadSpeed = rxDiff / 1.0;
            ifaceUploadSpeed = txDiff / 1.0;
            m_totalNetworkDownloadSpeed += ifaceDownloadSpeed;
            m_totalNetworkUploadSpeed += ifaceUploadSpeed;
        }
        m_prevNetStats[iface] = qMakePair(rxBytes, txBytes);

        NetInfo netInfo;
        netInfo.name = iface;
        netInfo.downloadSpeed = ifaceDownloadSpeed;
        netInfo.uploadSpeed = ifaceUploadSpeed;
        m_netInfos.append(netInfo);
    }

    file.close();

    qInfo() << "readProcNetStats: found" << m_netInfos.size() << "interfaces,"
            << "totalDownload=" << m_totalNetworkDownloadSpeed
            << "totalUpload=" << m_totalNetworkUploadSpeed;
    for (const auto &n : m_netInfos) {
        qInfo() << "  iface:" << n.name << "down=" << n.downloadSpeed << "up=" << n.uploadSpeed;
    }
}

// ============ 进程详细信息 ============

void TaskManagerDaemon::readProcessDetails(ProcessInfo &info)
{
    // 磁盘 I/O 已经在 refreshAll 中读取，这里不再重复读取
    // 网络速度：Linux 内核不支持按进程统计网络流量，所以每个进程的网络速度设为 0
    // 系统总网络速度在 readProcNetStats 中计算
    info.networkDownloadSpeed = 0.0;
    info.networkUploadSpeed = 0.0;
}

QString TaskManagerDaemon::getProcessName(int pid)
{
    QFile file(QString("/proc/%1/comm").arg(pid));
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString name = QString::fromUtf8(file.readAll()).trimmed();
        file.close();
        return name;
    }
    return QString::number(pid);
}

QString TaskManagerDaemon::getProcessStatus(int pid)
{
    QStringList lines = readProcFileLines(QString("/proc/%1/status").arg(pid));
    for (const QString &line : lines) {
        if (line.startsWith("State:")) {
            QString state = line.mid(6).trimmed();
            if (state.startsWith("S")) return "睡眠中";
            if (state.startsWith("R")) return "运行中";
            if (state.startsWith("D")) return "不可中断";
            if (state.startsWith("Z")) return "僵尸进程";
            if (state.startsWith("T")) return "已停止";
            return state;
        }
    }
    return "未知";
}

QString TaskManagerDaemon::getProcessUser(int pid)
{
    QStringList lines = readProcFileLines(QString("/proc/%1/status").arg(pid));
    for (const QString &line : lines) {
        if (line.startsWith("Uid:")) {
            QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
            if (parts.size() >= 2) {
                uid_t uid = parts[1].toUInt();
                struct passwd *pw = getpwuid(uid);
                if (pw) return QString::fromLatin1(pw->pw_name);
                return QString::number(uid);
            }
        }
    }
    return "unknown";
}

long long TaskManagerDaemon::getProcessUptime(int pid)
{
    QFile file(QString("/proc/%1/stat").arg(pid));
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString content = QString::fromUtf8(file.readAll());
        file.close();

        // 解析 /proc/PID/stat
        int closeParen = content.lastIndexOf(')');
        if (closeParen < 0) return 0;

        QString after = content.mid(closeParen + 2);
        QStringList fields = after.split(' ');

        // 第21个字段是 starttime (从系统启动开始的时钟滴答数)
        if (fields.size() >= 20) {
            long long starttime = fields[19].toLongLong();
            // 获取系统运行时间
            QFile uptimeFile("/proc/uptime");
            if (uptimeFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
                QString uptimeStr = QString::fromUtf8(uptimeFile.readAll()).split(' ').first();
                uptimeFile.close();
                double uptimeSeconds = uptimeStr.toDouble();
                long hertz = sysconf(_SC_CLK_TCK);
                if (hertz > 0) {
                    double processUptime = uptimeSeconds - (double)starttime / hertz;
                    return (long long)processUptime;
                }
            }
        }
    }
    return 0;
}

int TaskManagerDaemon::getProcessThreadCount(int pid)
{
    QStringList lines = readProcFileLines(QString("/proc/%1/status").arg(pid));
    for (const QString &line : lines) {
        if (line.startsWith("Threads:")) {
            return line.mid(8).trimmed().toInt();
        }
    }
    return 0;
}

int TaskManagerDaemon::getProcessHandleCount(int pid)
{
    QDir fdDir(QString("/proc/%1/fd").arg(pid));
    if (fdDir.exists()) {
        return fdDir.entryList(QDir::AllEntries | QDir::NoDotAndDotDot).size();
    }
    return 0;
}

long TaskManagerDaemon::getProcessMemoryBytes(int pid)
{
    QStringList lines = readProcFileLines(QString("/proc/%1/status").arg(pid));
    for (const QString &line : lines) {
        if (line.startsWith("VmRSS:")) {
            QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
            if (parts.size() >= 2) {
                long kb = parts[1].toLong();
                return kb * 1024; // kB -> bytes
            }
        }
    }
    return 0;
}

double TaskManagerDaemon::calculateCpuUsage(int pid)
{
    QFile file(QString("/proc/%1/stat").arg(pid));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return 0.0;

    QString content = QString::fromUtf8(file.readAll());
    file.close();

    int closeParen = content.lastIndexOf(')');
    if (closeParen < 0) return 0.0;

    QString after = content.mid(closeParen + 2);
    QStringList fields = after.split(' ');

    // 第14和15个字段是 utime 和 stime（从0开始索引）
    // /proc/[pid]/stat 格式: pid comm state ppid pgrp session tty_nr tpgid flags minflt cminflt majflt cmajflt utime stime ...
    if (fields.size() < 15) return 0.0;

    long long utime = fields[13].toLongLong();
    long long stime = fields[14].toLongLong();
    long long total = utime + stime;

    // 读取当前系统总 CPU 时间（从 /proc/stat 读取）
    long long currentSystemTime = 0;
    QFile statFile("/proc/stat");
    if (statFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString firstLine = QString::fromUtf8(statFile.readLine());
        statFile.close();
        if (firstLine.startsWith("cpu ")) {
            QStringList parts = firstLine.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
            if (parts.size() >= 5) {
                long long user = parts[1].toLongLong();
                long long nice = parts[2].toLongLong();
                long long system = parts[3].toLongLong();
                long long idle = parts[4].toLongLong();
                long long iowait = parts.size() > 5 ? parts[5].toLongLong() : 0;
                long long irq = parts.size() > 6 ? parts[6].toLongLong() : 0;
                long long softirq = parts.size() > 7 ? parts[7].toLongLong() : 0;
                long long steal = parts.size() > 8 ? parts[8].toLongLong() : 0;
                currentSystemTime = user + nice + system + idle + iowait + irq + softirq + steal;
            }
        }
    }

    if (m_prevCpuTimes.contains(pid)) {
        auto prev = m_prevCpuTimes[pid];
        long long diff = total - prev.first;
        long long systemDiff = currentSystemTime - prev.second;
        if (systemDiff > 0) {
            m_prevCpuTimes[pid] = qMakePair(total, currentSystemTime);
            return 100.0 * diff / systemDiff;
        }
    }

    m_prevCpuTimes[pid] = qMakePair(total, currentSystemTime);
    return 0.0;
}

double TaskManagerDaemon::calculateMemoryUsage(long memBytes)
{
    if (m_totalMemory > 0) {
        return 100.0 * memBytes / m_totalMemory;
    }
    return 0.0;
}

// ============ 历史数据 ============

void TaskManagerDaemon::appendHistory(QList<double> &history, double value)
{
    history.append(value);
    if (history.size() > 60) {
        history.removeFirst();
    }
}

// ============ 图标查找 ============

QString TaskManagerDaemon::findProcessIcon(const QString &name)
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
    auto resolveIconPath = [](const QString &iconName) -> QString {
        if (iconName.startsWith("file://"))
            return iconName;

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

        QStringList extensions = {".svg", ".png", ".xpm"};

        for (const QString &dir : searchDirs) {
            for (const QString &ext : extensions) {
                QString iconPath = dir + "/" + iconName + ext;
                if (QFile::exists(iconPath))
                    return QString("file://%1").arg(iconPath);
            }
        }

        // 只搜索常见子目录，避免遍历整个 /usr/share/icons（67975个文件）
        QStringList subDirs = {
            "hicolor/scalable/apps",
            "hicolor/48x48/apps",
            "hicolor/64x64/apps",
            "hicolor/32x32/apps",
            "hicolor/128x128/apps",
            "hicolor/256x256/apps",
            "Adwaita/scalable/apps",
            "Adwaita/48x48/apps",
            "gnome/scalable/apps",
            "breeze/apps",
            "Papirus/48x48/apps",
            "Papirus/64x64/apps",
        };
        for (const QString &subDir : subDirs) {
            QString dirPath = "/usr/share/icons/" + subDir;
            for (const QString &ext : extensions) {
                QString iconPath = dirPath + "/" + iconName + ext;
                if (QFile::exists(iconPath))
                    return QString("file://%1").arg(iconPath);
            }
        }

        return "";
    };

    // 从 iconMap 查找
    if (iconMap.contains(iconName)) {
        QString mappedIcon = iconMap[iconName];
        QString resolved = resolveIconPath(mappedIcon);
        if (!resolved.isEmpty())
            return resolved;
        return "";
    }

    // 尝试直接使用进程名查找图标文件
    {
        QString resolved = resolveIconPath(iconName);
        if (!resolved.isEmpty())
            return resolved;
    }

    // 尝试查找 .desktop 文件获取图标
    QStringList desktopDirs = {
        "/usr/share/applications",
        "/usr/local/share/applications",
        "/opt/TaskManager",
    };
    for (const QString &dir : desktopDirs) {
        QString desktopFile = dir + "/" + iconName + ".desktop";
        if (QFile::exists(desktopFile)) {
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
    }

    return "";
}

// ============ JSON 工具 ============

QString TaskManagerDaemon::processInfoToJson(const ProcessInfo &info)
{
    QJsonObject obj;
    obj["pid"] = info.pid;
    obj["name"] = info.name;
    obj["displayName"] = info.displayName;
    obj["iconPath"] = info.iconPath;
    obj["status"] = info.status;
    obj["user"] = info.user;
    obj["cpuUsage"] = info.cpuUsage;
    obj["memoryUsage"] = info.memoryUsage;
    obj["diskReadSpeed"] = info.diskReadSpeed;
    obj["diskWriteSpeed"] = info.diskWriteSpeed;
    obj["networkDownloadSpeed"] = info.networkDownloadSpeed;
    obj["networkUploadSpeed"] = info.networkUploadSpeed;
    obj["isUserProcess"] = info.isUserProcess;
    obj["memoryBytes"] = (qint64)info.memoryBytes;
    obj["threadCount"] = info.threadCount;
    obj["handleCount"] = info.handleCount;
    obj["uptime"] = (qint64)info.uptime;
    return QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Compact));
}

QStringList TaskManagerDaemon::getCurrentUsers()
{
    QStringList users;
    QProcess whoProcess;
    whoProcess.start("who", QStringList());
    whoProcess.waitForFinished(3000);
    QString output = QString::fromUtf8(whoProcess.readAllStandardOutput());

    QStringList lines = output.split('\n', Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        if (parts.size() >= 1 && !users.contains(parts[0])) {
            users.append(parts[0]);
        }
    }

    // 如果 who 命令没有输出，尝试读取 /var/run/utmp
    if (users.isEmpty()) {
        QProcess utmpProcess;
        utmpProcess.start("users", QStringList());
        utmpProcess.waitForFinished(3000);
        output = QString::fromUtf8(utmpProcess.readAllStandardOutput()).trimmed();
        if (!output.isEmpty()) {
            users = output.split(' ', Qt::SkipEmptyParts);
        }
    }

    return users;
}

// ============ D-Bus 接口实现 ============

QString TaskManagerDaemon::getAllProcesses()
{
    QJsonArray arr;
    for (const auto &info : m_processes) {
        arr.append(QJsonDocument::fromJson(processInfoToJson(info).toUtf8()).object());
    }
    return QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact));
}

double TaskManagerDaemon::getTotalCpuUsage()
{
    return m_totalCpuUsage;
}

double TaskManagerDaemon::getTotalMemoryUsage()
{
    return m_totalMemoryUsage;
}

QString TaskManagerDaemon::getTotalDiskSpeed()
{
    return QString("%1,%2").arg(m_totalDiskReadSpeed).arg(m_totalDiskWriteSpeed);
}

QString TaskManagerDaemon::getTotalNetworkSpeed()
{
    return QString("%1,%2").arg(m_totalNetworkDownloadSpeed).arg(m_totalNetworkUploadSpeed);
}

int TaskManagerDaemon::getTotalProcessCount()
{
    return m_processes.size();
}

int TaskManagerDaemon::getTotalThreadCount()
{
    return m_totalThreadCount;
}

int TaskManagerDaemon::getTotalHandleCount()
{
    return m_totalHandleCount;
}

QString TaskManagerDaemon::getCpuHistory()
{
    QJsonArray arr;
    for (double v : m_cpuHistory) {
        arr.append(v);
    }
    return QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact));
}

QString TaskManagerDaemon::getPerCpuUsage()
{
    QJsonArray arr;
    for (double v : m_perCpuUsage) {
        arr.append(v);
    }
    return QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact));
}

QString TaskManagerDaemon::getMemoryHistory()
{
    QJsonArray arr;
    for (double v : m_memoryHistory) {
        arr.append(v);
    }
    return QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact));
}

QString TaskManagerDaemon::getDiskHistory()
{
    QJsonArray arr;
    for (double v : m_diskHistory) {
        arr.append(v);
    }
    return QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact));
}

QString TaskManagerDaemon::getNetworkHistory()
{
    QJsonArray arr;
    for (double v : m_networkHistory) {
        arr.append(v);
    }
    return QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact));
}

QString TaskManagerDaemon::getGpuHistory()
{
    QJsonArray arr;
    for (double v : m_gpuHistory) {
        arr.append(v);
    }
    return QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact));
}

QString TaskManagerDaemon::getCpuInfo()
{
    QJsonObject obj;

    // 读取 /proc/cpuinfo
    QStringList cpuinfoLines = readProcFileLines("/proc/cpuinfo");
    QString modelName;
    for (const QString &line : cpuinfoLines) {
        if (line.startsWith("model name")) {
            int colonPos = line.indexOf(':');
            if (colonPos >= 0) {
                modelName = line.mid(colonPos + 1).trimmed();
            }
        }
    }
    obj["modelName"] = modelName;

    obj["coreCount"] = m_cpuCoreCount;
    obj["usage"] = m_totalCpuUsage;

    // 获取基准速度
    QStringList cpuinfoLines2 = readProcFileLines("/proc/cpuinfo");
    for (const QString &line : cpuinfoLines2) {
        if (line.startsWith("cpu MHz")) {
            int colonPos = line.indexOf(':');
            if (colonPos >= 0) {
                double mhz = line.mid(colonPos + 1).trimmed().toDouble();
                obj["speedMHz"] = mhz;
            }
            break;
        }
    }

    // 获取缓存信息
    long long l1Cache = 0, l2Cache = 0, l3Cache = 0;
    for (int i = 0; i < m_cpuCoreCount && i < 1; i++) {
        QDir cacheDir(QString("/sys/devices/system/cpu/cpu%1/cache").arg(i));
        if (cacheDir.exists()) {
            QStringList cacheDirs = cacheDir.entryList(QStringList() << "index*", QDir::Dirs, QDir::Name);
            for (const QString &cacheIdx : cacheDirs) {
                QFile sizeFile(QString("/sys/devices/system/cpu/cpu%1/cache/%2/size").arg(i).arg(cacheIdx));
                if (sizeFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
                    QString sizeStr = QString::fromUtf8(sizeFile.readAll()).trimmed();
                    sizeFile.close();
                    long long size = 0;
                    if (sizeStr.endsWith("K")) {
                        size = sizeStr.left(sizeStr.length() - 1).toLongLong() * 1024;
                    } else if (sizeStr.endsWith("M")) {
                        size = sizeStr.left(sizeStr.length() - 1).toLongLong() * 1024 * 1024;
                    }
                    if (cacheIdx == "index0" || cacheIdx == "index1") {
                        l1Cache += size;
                    } else if (cacheIdx == "index2") {
                        l2Cache += size;
                    } else if (cacheIdx == "index3") {
                        l3Cache = size;
                    }
                }
            }
            break;
        }
    }

    obj["l1Cache"] = (qint64)l1Cache;
    obj["l2Cache"] = (qint64)l2Cache;
    obj["l3Cache"] = (qint64)l3Cache;

    // 获取运行时间
    QFile uptimeFile("/proc/uptime");
    if (uptimeFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString uptimeStr = QString::fromUtf8(uptimeFile.readAll()).split(' ').first();
        uptimeFile.close();
        obj["uptime"] = uptimeStr.toDouble();
    }

    return QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Compact));
}

QString TaskManagerDaemon::getMemoryInfo()
{
    QJsonObject obj;
    obj["totalMemory"] = (qint64)m_totalMemory;
    obj["availableMemory"] = (qint64)m_availableMemory;
    obj["usage"] = m_totalMemoryUsage;
    return QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Compact));
}

QString TaskManagerDaemon::getDiskInfo()
{
    QJsonArray arr;
    for (const auto &disk : m_diskInfos) {
        QJsonObject obj;
        obj["name"] = disk.name;
        obj["mountPoint"] = disk.mountPoint;
        obj["totalBytes"] = (qint64)disk.totalBytes;
        obj["usedBytes"] = (qint64)disk.usedBytes;
        obj["readSpeed"] = disk.readSpeed;
        obj["writeSpeed"] = disk.writeSpeed;
        arr.append(obj);
    }
    return QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact));
}

QString TaskManagerDaemon::getNetworkInfo()
{
    QJsonArray arr;
    for (const auto &net : m_netInfos) {
        QJsonObject obj;
        obj["name"] = net.name;
        obj["downloadSpeed"] = net.downloadSpeed;
        obj["uploadSpeed"] = net.uploadSpeed;
        arr.append(obj);
    }
    return QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact));
}

QString TaskManagerDaemon::getGpuInfo()
{
    QJsonObject obj;
    obj["name"] = m_gpuName;
    obj["memoryTotal"] = m_gpuMemoryTotal;
    obj["memoryUsed"] = m_gpuMemoryUsed;
    obj["usage"] = m_gpuUsage;
    return QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Compact));
}

QString TaskManagerDaemon::getUsers()
{
    QJsonArray arr;
    QStringList users = getCurrentUsers();
    for (const QString &user : users) {
        QJsonObject obj;
        obj["name"] = user;

        // 计算该用户启动的进程的资源占用
        double totalCpu = 0.0, totalMem = 0.0, totalDisk = 0.0, totalNet = 0.0;
        int processCount = 0;
        for (const auto &proc : m_processes) {
            if (proc.user == user) {
                totalCpu += proc.cpuUsage;
                totalMem += proc.memoryUsage;
                totalDisk += proc.diskReadSpeed + proc.diskWriteSpeed;
                totalNet += proc.networkDownloadSpeed + proc.networkUploadSpeed;
                processCount++;
            }
        }

        obj["cpuUsage"] = totalCpu;
        obj["memoryUsage"] = totalMem;
        obj["diskUsage"] = totalDisk;
        obj["networkUsage"] = totalNet;
        obj["processCount"] = processCount;
        arr.append(obj);
    }
    return QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact));
}

QString TaskManagerDaemon::getServices()
{
    QJsonArray arr;

    QProcess systemctlProcess;
    systemctlProcess.start("systemctl", QStringList()
        << "list-units"
        << "--type=service"
        << "--all"
        << "--no-legend"
        << "--no-pager");
    systemctlProcess.waitForFinished(10000);
    QString output = QString::fromUtf8(systemctlProcess.readAllStandardOutput());

    QStringList lines = output.split('\n', Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        QString trimmed = line.trimmed();
        if (trimmed.isEmpty()) continue;

        // 格式: UNIT LOAD ACTIVE SUB DESCRIPTION
        QStringList parts = trimmed.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        if (parts.size() < 4) continue;

        QJsonObject obj;
        obj["name"] = parts[0];
        obj["load"] = parts[1];
        obj["active"] = parts[2];
        obj["sub"] = parts[3];
        obj["description"] = parts.mid(4).join(' ');

        // 获取 PID
        QString serviceName = parts[0];
        QProcess pidProcess;
        pidProcess.start("systemctl", QStringList()
            << "show"
            << serviceName
            << "--property=MainPID"
            << "--no-pager");
        pidProcess.waitForFinished(3000);
        QString pidOutput = QString::fromUtf8(pidProcess.readAllStandardOutput()).trimmed();
        if (pidOutput.startsWith("MainPID=")) {
            QString pidStr = pidOutput.mid(8).trimmed();
            obj["pid"] = pidStr.toInt();
        } else {
            obj["pid"] = 0;
        }

        // 获取状态
        if (parts[2] == "active" && parts[3] == "running") {
            obj["status"] = "运行中";
        } else if (parts[2] == "active" && parts[3] == "exited") {
            obj["status"] = "已退出";
        } else if (parts[2] == "inactive" || parts[2] == "dead") {
            obj["status"] = "已停止";
        } else if (parts[2] == "failed") {
            obj["status"] = "失败";
        } else {
            obj["status"] = parts[2] + "/" + parts[3];
        }

        arr.append(obj);
    }

    return QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact));
}

bool TaskManagerDaemon::startService(const QString &serviceName)
{
    QProcess process;
    process.start("systemctl", QStringList() << "start" << serviceName);
    process.waitForFinished(10000);
    return process.exitCode() == 0;
}

bool TaskManagerDaemon::stopService(const QString &serviceName)
{
    QProcess process;
    process.start("systemctl", QStringList() << "stop" << serviceName);
    process.waitForFinished(10000);
    return process.exitCode() == 0;
}

bool TaskManagerDaemon::restartService(const QString &serviceName)
{
    QProcess process;
    process.start("systemctl", QStringList() << "restart" << serviceName);
    process.waitForFinished(10000);
    return process.exitCode() == 0;
}
