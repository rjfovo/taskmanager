#include "diskmonitor.h"
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>
#include <QDir>
#include <QStorageInfo>
#include <QDebug>

DiskMonitor::DiskMonitor(QObject *parent)
    : QObject(parent)
{
    readDiskList();

    m_timer = new QTimer(this);
    m_timer->setInterval(1000);
    connect(m_timer, &QTimer::timeout, this, &DiskMonitor::refreshData);
    m_timer->start();
}

QStringList DiskMonitor::diskNames() const
{
    QStringList names;
    for (const auto &disk : m_disks) {
        names.append(disk.name);
    }
    return names;
}

int DiskMonitor::diskCount() const
{
    return m_disks.size();
}

QString DiskMonitor::diskName(int index) const
{
    if (index >= 0 && index < m_disks.size())
        return m_disks[index].name;
    return "";
}

QString DiskMonitor::diskMountPoint(int index) const
{
    if (index >= 0 && index < m_disks.size())
        return m_disks[index].mountPoint;
    return "";
}

QString DiskMonitor::diskFilesystem(int index) const
{
    if (index >= 0 && index < m_disks.size())
        return m_disks[index].filesystem;
    return "";
}

double DiskMonitor::diskTotalSize(int index) const
{
    if (index >= 0 && index < m_disks.size())
        return static_cast<double>(m_disks[index].totalSize);
    return 0.0;
}

double DiskMonitor::diskUsedSize(int index) const
{
    if (index >= 0 && index < m_disks.size())
        return static_cast<double>(m_disks[index].usedSize);
    return 0.0;
}

double DiskMonitor::diskUsagePercent(int index) const
{
    if (index >= 0 && index < m_disks.size()) {
        const auto &disk = m_disks[index];
        if (disk.totalSize > 0)
            return 100.0 * disk.usedSize / disk.totalSize;
    }
    return 0.0;
}

double DiskMonitor::diskReadSpeed(int index) const
{
    if (index >= 0 && index < m_disks.size())
        return m_disks[index].readSpeed;
    return 0.0;
}

double DiskMonitor::diskWriteSpeed(int index) const
{
    if (index >= 0 && index < m_disks.size())
        return m_disks[index].writeSpeed;
    return 0.0;
}

QList<double> DiskMonitor::diskReadHistory(int index) const
{
    if (index >= 0 && index < m_disks.size())
        return m_disks[index].readHistory;
    return QList<double>();
}

QList<double> DiskMonitor::diskWriteHistory(int index) const
{
    if (index >= 0 && index < m_disks.size())
        return m_disks[index].writeHistory;
    return QList<double>();
}

void DiskMonitor::refreshData()
{
    readDiskStats();
    emit diskDataChanged();
}

void DiskMonitor::readDiskList()
{
    m_disks.clear();

    QFile file("/proc/mounts");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    QTextStream in(&file);
    while (!in.atEnd()) {
        QString line = in.readLine();
        QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        if (parts.size() < 3)
            continue;

        QString device = parts[0];
        QString mountPoint = parts[1];
        QString filesystem = parts[2];

        // 只显示物理磁盘挂载点
        if (!device.startsWith("/dev/"))
            continue;

        // 跳过特殊文件系统
        if (filesystem == "proc" || filesystem == "sysfs" || filesystem == "tmpfs" ||
            filesystem == "devtmpfs" || filesystem == "cgroup" || filesystem == "cgroup2" ||
            filesystem == "pstore" || filesystem == "efivarfs" || filesystem == "bpf" ||
            filesystem == "debugfs" || filesystem == "tracefs" || filesystem == "securityfs" ||
            filesystem == "configfs" || filesystem == "devpts" || filesystem == "mqueue" ||
            filesystem == "hugetlbfs" || filesystem == "autofs" || filesystem == "overlay")
            continue;

        // 使用 QStorageInfo 获取大小信息
        QStorageInfo storage(mountPoint);
        if (!storage.isValid() || storage.bytesTotal() == 0)
            continue;

        DiskInfo info;
        info.name = device.mid(5); // 去掉 /dev/
        info.mountPoint = mountPoint;
        info.filesystem = filesystem;
        info.totalSize = storage.bytesTotal();
        info.usedSize = storage.bytesTotal() - storage.bytesAvailable();

        m_disks.append(info);
    }
    file.close();

    emit diskListChanged();
}

void DiskMonitor::readDiskStats()
{
    QFile file("/proc/diskstats");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    QTextStream in(&file);
    QHash<QString, QPair<long long, long long>> currentStats;

    // /proc files have size 0, so atEnd() returns true immediately.
    // Use readLine() and check for null string instead.
    while (true) {
        QString line = in.readLine();
        if (line.isNull()) // end of file for /proc files
            break;
        QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        if (parts.size() < 14)
            continue;

        QString name = parts[2];
        long long readSectors = parts[5].toLongLong();
        long long writeSectors = parts[9].toLongLong();

        currentStats[name] = qMakePair(readSectors, writeSectors);
    }
    file.close();

    // 更新每个磁盘的速度
    for (int i = 0; i < m_disks.size(); i++) {
        QString diskName = m_disks[i].name;
        if (!currentStats.contains(diskName))
            continue;

        auto current = currentStats[diskName];

        if (m_prevDiskStats.contains(diskName)) {
            auto prev = m_prevDiskStats[diskName];
            long long readDiff = current.first - prev.first;
            long long writeDiff = current.second - prev.second;

            m_disks[i].readSpeed = readDiff * 512.0; // sectors to bytes/s
            m_disks[i].writeSpeed = writeDiff * 512.0;

            m_disks[i].readHistory.append(m_disks[i].readSpeed);
            m_disks[i].writeHistory.append(m_disks[i].writeSpeed);

            if (m_disks[i].readHistory.size() > m_maxHistoryPoints)
                m_disks[i].readHistory.removeFirst();
            if (m_disks[i].writeHistory.size() > m_maxHistoryPoints)
                m_disks[i].writeHistory.removeFirst();
        }

        m_prevDiskStats[diskName] = current;
    }
}
