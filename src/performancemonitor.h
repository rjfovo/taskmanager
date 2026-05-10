#ifndef PERFORMANCEMONITOR_H
#define PERFORMANCEMONITOR_H

#include <QObject>
#include <QTimer>
#include <QList>
#include <QFile>

class PerformanceMonitor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QList<double> cpuHistory READ cpuHistory NOTIFY cpuHistoryChanged)
    Q_PROPERTY(QList<double> memoryHistory READ memoryHistory NOTIFY memoryHistoryChanged)
    Q_PROPERTY(QList<double> diskReadHistory READ diskReadHistory NOTIFY diskHistoryChanged)
    Q_PROPERTY(QList<double> diskWriteHistory READ diskWriteHistory NOTIFY diskHistoryChanged)
    Q_PROPERTY(QList<double> networkDownloadHistory READ networkDownloadHistory NOTIFY networkHistoryChanged)
    Q_PROPERTY(QList<double> networkUploadHistory READ networkUploadHistory NOTIFY networkHistoryChanged)
    Q_PROPERTY(QList<double> gpuUsageHistory READ gpuUsageHistory NOTIFY gpuHistoryChanged)
    Q_PROPERTY(int maxDataPoints READ maxDataPoints CONSTANT)

public:
    explicit PerformanceMonitor(QObject *parent = nullptr);

    QList<double> cpuHistory() const { return m_cpuHistory; }
    QList<double> memoryHistory() const { return m_memoryHistory; }
    QList<double> diskReadHistory() const { return m_diskReadHistory; }
    QList<double> diskWriteHistory() const { return m_diskWriteHistory; }
    QList<double> networkDownloadHistory() const { return m_networkDownloadHistory; }
    QList<double> networkUploadHistory() const { return m_networkUploadHistory; }
    QList<double> gpuUsageHistory() const { return m_gpuUsageHistory; }
    int maxDataPoints() const { return 60; }

signals:
    void cpuHistoryChanged();
    void memoryHistoryChanged();
    void diskHistoryChanged();
    void networkHistoryChanged();
    void gpuHistoryChanged();

private slots:
    void refreshData();

private:
    void readCpuUsage();
    void readMemoryUsage();
    void readDiskUsage();
    void readNetworkUsage();
    void readGpuUsage();

    QTimer *m_timer;
    QList<double> m_cpuHistory;
    QList<double> m_memoryHistory;
    QList<double> m_diskReadHistory;
    QList<double> m_diskWriteHistory;
    QList<double> m_networkDownloadHistory;
    QList<double> m_networkUploadHistory;
    QList<double> m_gpuUsageHistory;

    // For calculating deltas
    long long m_prevCpuTotal = 0;
    long long m_prevCpuIdle = 0;
    long long m_prevDiskRead = 0;
    long long m_prevDiskWrite = 0;
    long long m_prevNetRx = 0;
    long long m_prevNetTx = 0;
};

#endif // PERFORMANCEMONITOR_H
