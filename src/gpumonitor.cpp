#include "gpumonitor.h"
#include <QFile>
#include <QTextStream>
#include <QDebug>

GpuMonitor::GpuMonitor(QObject *parent)
    : QObject(parent)
{
    // 尝试获取GPU名称
    readGpuStats();

    m_timer = new QTimer(this);
    m_timer->setInterval(1000);
    connect(m_timer, &QTimer::timeout, this, &GpuMonitor::refreshData);
    m_timer->start();
}

void GpuMonitor::refreshData()
{
    readGpuStats();
}

void GpuMonitor::readGpuStats()
{
    // 尝试从不同来源读取GPU信息
    if (m_gpuName.isEmpty()) {
        // 尝试从 lspci 获取GPU名称
        QProcess lspci;
        lspci.start("lspci", QStringList() << "-nn");
        if (lspci.waitForFinished(3000)) {
            QString output = QString::fromUtf8(lspci.readAllStandardOutput());
            QStringList lines = output.split('\n');
            for (const QString &line : lines) {
                if (line.contains("VGA") || line.contains("3D") || line.contains("Display")) {
                    // 提取名称
                    int idx = line.indexOf("]: ");
                    if (idx >= 0) {
                        m_gpuName = line.mid(idx + 3).trimmed();
                        // 去掉括号中的设备ID
                        int parenIdx = m_gpuName.indexOf(" [");
                        if (parenIdx >= 0)
                            m_gpuName = m_gpuName.left(parenIdx).trimmed();
                    }
                    break;
                }
            }
        }
    }

    // NVIDIA GPU
    readGpuFromNvidia();

    // AMD GPU
    if (m_gpuUsage == 0.0)
        readGpuFromAmd();

    // Intel GPU
    if (m_gpuUsage == 0.0)
        readGpuFromIntel();

    m_usageHistory.append(m_gpuUsage);
    if (m_usageHistory.size() > m_maxHistoryPoints)
        m_usageHistory.removeFirst();

    emit gpuDataChanged();
}

void GpuMonitor::readGpuFromNvidia()
{
    QProcess process;
    process.start("nvidia-smi",
                  QStringList() << "--query-gpu=utilization.gpu,utilization.memory,name"
                                << "--format=csv,noheader,nounits");
    if (process.waitForFinished(3000)) {
        QString output = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
        if (!output.isEmpty()) {
            QStringList parts = output.split(", ");
            if (parts.size() >= 3) {
                m_gpuUsage = parts[0].toDouble();
                m_gpuMemoryUsage = parts[1].toDouble();
                if (m_gpuName.isEmpty())
                    m_gpuName = parts[2].trimmed();
            }
        }
    }
}

void GpuMonitor::readGpuFromAmd()
{
    QFile file("/sys/class/drm/card0/device/gpu_busy_percent");
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_gpuUsage = QString::fromUtf8(file.readAll()).trimmed().toDouble();
        file.close();

        if (m_gpuName.isEmpty())
            m_gpuName = "AMD GPU";
    }
}

void GpuMonitor::readGpuFromIntel()
{
    QFile file("/sys/class/drm/card0/gt_cur_freq_mhz");
    if (file.exists()) {
        QFile maxFreq("/sys/class/drm/card0/gt_max_freq_mhz");
        QFile curFreq("/sys/class/drm/card0/gt_cur_freq_mhz");
        if (maxFreq.open(QIODevice::ReadOnly) && curFreq.open(QIODevice::ReadOnly)) {
            double max = QString::fromUtf8(maxFreq.readAll()).trimmed().toDouble();
            double cur = QString::fromUtf8(curFreq.readAll()).trimmed().toDouble();
            if (max > 0)
                m_gpuUsage = 100.0 * cur / max;
            maxFreq.close();
            curFreq.close();
        }

        if (m_gpuName.isEmpty())
            m_gpuName = "Intel GPU";
    }
}
