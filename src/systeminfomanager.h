#ifndef SYSTEMINFOMANAGER_H
#define SYSTEMINFOMANAGER_H

#include <QObject>
#include <QTimer>

class SystemInfoManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString cpuName READ cpuName NOTIFY infoChanged)
    Q_PROPERTY(double cpuBaseSpeed READ cpuBaseSpeed NOTIFY infoChanged)
    Q_PROPERTY(double cpuCurrentSpeed READ cpuCurrentSpeed NOTIFY infoChanged)
    Q_PROPERTY(int cpuSockets READ cpuSockets NOTIFY infoChanged)
    Q_PROPERTY(int cpuCores READ cpuCores NOTIFY infoChanged)
    Q_PROPERTY(int cpuLogicalProcessors READ cpuLogicalProcessors NOTIFY infoChanged)
    Q_PROPERTY(bool virtualizationEnabled READ virtualizationEnabled NOTIFY infoChanged)
    Q_PROPERTY(QString l1Cache READ l1Cache NOTIFY infoChanged)
    Q_PROPERTY(QString l2Cache READ l2Cache NOTIFY infoChanged)
    Q_PROPERTY(QString l3Cache READ l3Cache NOTIFY infoChanged)
    Q_PROPERTY(double cpuUsage READ cpuUsage NOTIFY infoChanged)
    Q_PROPERTY(double cpuSpeed READ cpuSpeed NOTIFY infoChanged)
    Q_PROPERTY(QString uptime READ uptime NOTIFY infoChanged)
    Q_PROPERTY(int processCount READ processCount NOTIFY infoChanged)
    Q_PROPERTY(int threadCount READ threadCount NOTIFY infoChanged)
    Q_PROPERTY(int handleCount READ handleCount NOTIFY infoChanged)
    Q_PROPERTY(double totalMemory READ totalMemory NOTIFY infoChanged)

public:
    explicit SystemInfoManager(QObject *parent = nullptr);

    QString cpuName() const { return m_cpuName; }
    double cpuBaseSpeed() const { return m_cpuBaseSpeed; }
    double cpuCurrentSpeed() const { return m_cpuCurrentSpeed; }
    int cpuSockets() const { return m_cpuSockets; }
    int cpuCores() const { return m_cpuCores; }
    int cpuLogicalProcessors() const { return m_cpuLogicalProcessors; }
    bool virtualizationEnabled() const { return m_virtualizationEnabled; }
    QString l1Cache() const { return m_l1Cache; }
    QString l2Cache() const { return m_l2Cache; }
    QString l3Cache() const { return m_l3Cache; }
    double cpuUsage() const { return m_cpuUsage; }
    double cpuSpeed() const { return m_cpuCurrentSpeed; }
    QString uptime() const { return m_uptime; }
    int processCount() const { return m_processCount; }
    int threadCount() const { return m_threadCount; }
    int handleCount() const { return m_handleCount; }
    double totalMemory() const { return m_totalMemory; }

signals:
    void infoChanged();

private slots:
    void refreshInfo();

private:
    void readCpuInfo();
    void readCpuUsage();
    void readUptime();
    void readProcessStats();
    void readMemoryInfo();

    QTimer *m_timer;
    QString m_cpuName;
    double m_cpuBaseSpeed = 0.0;
    double m_cpuCurrentSpeed = 0.0;
    int m_cpuSockets = 1;
    int m_cpuCores = 0;
    int m_cpuLogicalProcessors = 0;
    bool m_virtualizationEnabled = false;
    QString m_l1Cache;
    QString m_l2Cache;
    QString m_l3Cache;
    double m_cpuUsage = 0.0;
    QString m_uptime;
    int m_processCount = 0;
    int m_threadCount = 0;
    int m_handleCount = 0;

    double m_totalMemory = 0;
    long long m_prevTotal = 0;
    long long m_prevIdle = 0;
};

#endif // SYSTEMINFOMANAGER_H
