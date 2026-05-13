#include "performancemonitor.h"
#include <QFile>
#include <QTextStream>
#include <QDebug>
#include <QRegularExpression>
#include <QProcess>

PerformanceMonitor::PerformanceMonitor(QObject *parent)
    : QObject(parent)
{
    m_timer = new QTimer(this);
    m_timer->setInterval(1000); // 每秒刷新
    connect(m_timer, &QTimer::timeout, this, &PerformanceMonitor::refreshData);
    m_timer->start();
}

void PerformanceMonitor::refreshData()
{
    readCpuUsage();
    readMemoryUsage();
    readDiskUsage();
    readNetworkUsage();
    readGpuUsage();
}

void PerformanceMonitor::readCpuUsage()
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

    long long total = user + nice + system + idle + iowait + irq + softirq + steal;

    if (m_prevCpuTotal > 0) {
        long long totalDiff = total - m_prevCpuTotal;
        long long idleDiff = idle - m_prevCpuIdle;

        double usage = 0.0;
        if (totalDiff > 0) {
            usage = 100.0 * (1.0 - (double)idleDiff / totalDiff);
            if (usage < 0) usage = 0;
            if (usage > 100) usage = 100;
        }

        m_cpuHistory.append(usage);
        if (m_cpuHistory.size() > 60)
            m_cpuHistory.removeFirst();

        emit cpuHistoryChanged();
    }

    m_prevCpuTotal = total;
    m_prevCpuIdle = idle;
    file.close();
}

void PerformanceMonitor::readMemoryUsage()
{
    QFile file("/proc/meminfo");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    QTextStream in(&file);
    long totalMem = 0;
    long availMem = 0;

    // /proc files have size 0, so atEnd() returns true immediately.
    while (true) {
        QString line = in.readLine();
        if (line.isNull()) break;
        if (line.startsWith("MemTotal:")) {
            QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
            if (parts.size() >= 2)
                totalMem = parts[1].toLong();
        } else if (line.startsWith("MemAvailable:")) {
            QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
            if (parts.size() >= 2)
                availMem = parts[1].toLong();
        }
    }
    file.close();

    double usage = 0.0;
    if (totalMem > 0) {
        usage = 100.0 * (1.0 - (double)availMem / totalMem);
    }

    m_memoryHistory.append(usage);
    if (m_memoryHistory.size() > 60)
        m_memoryHistory.removeFirst();

    emit memoryHistoryChanged();
}

void PerformanceMonitor::readDiskUsage()
{
    QFile file("/proc/diskstats");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    QTextStream in(&file);
    long long totalRead = 0;
    long long totalWrite = 0;

    // /proc files have size 0, so atEnd() returns true immediately.
    while (true) {
        QString line = in.readLine();
        if (line.isNull()) break;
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

        totalRead += parts[5].toLongLong();
        totalWrite += parts[9].toLongLong();
    }
    file.close();

    if (m_prevDiskRead > 0) {
        double readSpeed = (totalRead - m_prevDiskRead) * 512.0; // sectors to bytes/s
        double writeSpeed = (totalWrite - m_prevDiskWrite) * 512.0;

        m_diskReadHistory.append(readSpeed);
        m_diskWriteHistory.append(writeSpeed);

        if (m_diskReadHistory.size() > 60)
            m_diskReadHistory.removeFirst();
        if (m_diskWriteHistory.size() > 60)
            m_diskWriteHistory.removeFirst();

        emit diskHistoryChanged();
    }

    m_prevDiskRead = totalRead;
    m_prevDiskWrite = totalWrite;
}

void PerformanceMonitor::readNetworkUsage()
{
    QFile file("/proc/net/dev");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    QTextStream in(&file);
    in.readLine(); // skip header
    in.readLine(); // skip header

    long long totalRx = 0;
    long long totalTx = 0;

    // /proc files have size 0, so atEnd() returns true immediately.
    while (true) {
        QString line = in.readLine();
        if (line.isNull()) break;
        line = line.trimmed();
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

    if (m_prevNetRx > 0) {
        double downloadSpeed = (totalRx - m_prevNetRx); // bytes/s
        double uploadSpeed = (totalTx - m_prevNetTx);

        m_networkDownloadHistory.append(downloadSpeed);
        m_networkUploadHistory.append(uploadSpeed);

        if (m_networkDownloadHistory.size() > 60)
            m_networkDownloadHistory.removeFirst();
        if (m_networkUploadHistory.size() > 60)
            m_networkUploadHistory.removeFirst();

        emit networkHistoryChanged();
    }

    m_prevNetRx = totalRx;
    m_prevNetTx = totalTx;
}

void PerformanceMonitor::readGpuUsage()
{
    // 尝试多种方式读取GPU使用率
    double usage = 0.0;

    // 1. 尝试 nvidia-smi
    QProcess nvidiaProcess;
    nvidiaProcess.start("nvidia-smi", QStringList() << "--query-gpu=utilization.gpu" << "--format=csv,noheader,nounits");
    if (nvidiaProcess.waitForFinished(3000)) {
        QString output = QString::fromUtf8(nvidiaProcess.readAllStandardOutput()).trimmed();
        if (!output.isEmpty()) {
            usage = output.toDouble();
        }
    }

    // 2. 尝试读取 AMD GPU 信息
    if (usage == 0.0) {
        QFile amdFile("/sys/class/drm/card0/device/gpu_busy_percent");
        if (amdFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            usage = QString::fromUtf8(amdFile.readAll()).trimmed().toDouble();
            amdFile.close();
        }
    }

    // 3. 尝试读取 Intel GPU 信息
    if (usage == 0.0) {
        QFile intelFile("/sys/class/drm/card0/gt_cur_freq_mhz");
        if (intelFile.exists()) {
            // Intel GPU 通过频率估算使用率
            QFile maxFreq("/sys/class/drm/card0/gt_max_freq_mhz");
            QFile curFreq("/sys/class/drm/card0/gt_cur_freq_mhz");
            if (maxFreq.open(QIODevice::ReadOnly) && curFreq.open(QIODevice::ReadOnly)) {
                double max = QString::fromUtf8(maxFreq.readAll()).trimmed().toDouble();
                double cur = QString::fromUtf8(curFreq.readAll()).trimmed().toDouble();
                if (max > 0)
                    usage = 100.0 * cur / max;
                maxFreq.close();
                curFreq.close();
            }
        }
    }

    m_gpuUsageHistory.append(usage);
    if (m_gpuUsageHistory.size() > 60)
        m_gpuUsageHistory.removeFirst();

    emit gpuHistoryChanged();
}
