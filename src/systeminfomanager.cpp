#include "systeminfomanager.h"
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>
#include <QDir>
#include <QDebug>

SystemInfoManager::SystemInfoManager(QObject *parent)
    : QObject(parent)
{
    // 一次性读取静态信息
    readCpuInfo();

    m_timer = new QTimer(this);
    m_timer->setInterval(2000);
    connect(m_timer, &QTimer::timeout, this, &SystemInfoManager::refreshInfo);
    m_timer->start();

    // 初始刷新
    refreshInfo();
}

void SystemInfoManager::refreshInfo()
{
    readCpuUsage();
    readUptime();
    readProcessStats();
    readMemoryInfo();
    emit infoChanged();
}

void SystemInfoManager::readCpuInfo()
{
    QFile file("/proc/cpuinfo");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    QTextStream in(&file);
    int coreCount = 0;
    bool hasSvm = false;
    bool hasVmx = false;

    while (!in.atEnd()) {
        QString line = in.readLine();

        if (line.startsWith("model name")) {
            if (m_cpuName.isEmpty()) {
                m_cpuName = line.mid(line.indexOf(':') + 2).trimmed();
            }
        }

        if (line.startsWith("cpu MHz")) {
            double speed = line.mid(line.indexOf(':') + 2).trimmed().toDouble();
            if (speed > m_cpuCurrentSpeed)
                m_cpuCurrentSpeed = speed;
        }

        if (line.startsWith("processor")) {
            coreCount++;
        }

        if (line.contains("svm"))
            hasSvm = true;
        if (line.contains("vmx"))
            hasVmx = true;

        if (line.startsWith("cache size")) {
            if (m_l3Cache.isEmpty()) {
                m_l3Cache = line.mid(line.indexOf(':') + 2).trimmed();
            }
        }
    }
    file.close();

    m_cpuCores = coreCount / 2; // 假设超线程，物理核心数 = 逻辑处理器 / 2
    m_cpuLogicalProcessors = coreCount;

    // 读取 L1/L2 缓存
    QFile l1File("/sys/devices/system/cpu/cpu0/cache/index1/size");
    if (l1File.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_l1Cache = QString::fromUtf8(l1File.readAll()).trimmed();
        l1File.close();
    }

    QFile l2File("/sys/devices/system/cpu/cpu0/cache/index2/size");
    if (l2File.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_l2Cache = QString::fromUtf8(l2File.readAll()).trimmed();
        l2File.close();
    }

    QFile l3File("/sys/devices/system/cpu/cpu0/cache/index3/size");
    if (l3File.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_l3Cache = QString::fromUtf8(l3File.readAll()).trimmed();
        l3File.close();
    }

    m_virtualizationEnabled = hasSvm || hasVmx;

    // 读取基准速度
    QFile cpuInfoMax("/sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_max_freq");
    if (cpuInfoMax.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_cpuBaseSpeed = QString::fromUtf8(cpuInfoMax.readAll()).trimmed().toDouble() / 1000000.0;
        cpuInfoMax.close();
    } else {
        // 回退：从 /proc/cpuinfo 获取
        m_cpuBaseSpeed = m_cpuCurrentSpeed;
    }
}

void SystemInfoManager::readMemoryInfo()
{
    QFile file("/proc/meminfo");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    QTextStream in(&file);
    while (!in.atEnd()) {
        QString line = in.readLine();
        if (line.startsWith("MemTotal:")) {
            QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
            if (parts.size() >= 2) {
                m_totalMemory = parts[1].toLong() * 1024.0; // kB to bytes
            }
            break;
        }
    }
    file.close();
}

void SystemInfoManager::readCpuUsage()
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

    if (m_prevTotal > 0) {
        long long totalDiff = total - m_prevTotal;
        long long idleDiff = idle - m_prevIdle;

        if (totalDiff > 0) {
            m_cpuUsage = 100.0 * (1.0 - (double)idleDiff / totalDiff);
            if (m_cpuUsage < 0) m_cpuUsage = 0;
            if (m_cpuUsage > 100) m_cpuUsage = 100;
        }
    }

    m_prevTotal = total;
    m_prevIdle = idle;
    file.close();

    // 读取当前CPU速度
    QFile curFreq("/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq");
    if (curFreq.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_cpuCurrentSpeed = QString::fromUtf8(curFreq.readAll()).trimmed().toDouble() / 1000000.0;
        curFreq.close();
    }
}

void SystemInfoManager::readUptime()
{
    QFile file("/proc/uptime");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    QString content = QString::fromUtf8(file.readAll());
    file.close();

    double uptimeSeconds = content.split(' ')[0].toDouble();
    int days = static_cast<int>(uptimeSeconds) / 86400;
    int hours = (static_cast<int>(uptimeSeconds) % 86400) / 3600;
    int minutes = (static_cast<int>(uptimeSeconds) % 3600) / 60;
    int seconds = static_cast<int>(uptimeSeconds) % 60;

    m_uptime = QString("%1:%2:%3:%4")
                   .arg(days, 2, 10, QChar('0'))
                   .arg(hours, 2, 10, QChar('0'))
                   .arg(minutes, 2, 10, QChar('0'))
                   .arg(seconds, 2, 10, QChar('0'));
}

void SystemInfoManager::readProcessStats()
{
    QDir procDir("/proc");
    QStringList entries = procDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);

    m_processCount = 0;
    m_threadCount = 0;
    m_handleCount = 0;

    for (const QString &entry : entries) {
        bool ok;
        int pid = entry.toInt(&ok);
        if (!ok) continue;

        m_processCount++;

        // 读取线程数
        QFile statusFile(QString("/proc/%1/status").arg(pid));
        if (statusFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream in(&statusFile);
            while (!in.atEnd()) {
                QString line = in.readLine();
                if (line.startsWith("Threads:")) {
                    m_threadCount += line.mid(8).trimmed().toInt();
                }
            }
            statusFile.close();
        }

        // 读取句柄数（文件描述符）
        QDir fdDir(QString("/proc/%1/fd").arg(pid));
        if (fdDir.exists()) {
            m_handleCount += fdDir.entryList(QDir::AllEntries | QDir::NoDotAndDotDot).size();
        }
    }
}
