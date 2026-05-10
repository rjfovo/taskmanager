#ifndef GPUMONITOR_H
#define GPUMONITOR_H

#include <QObject>
#include <QTimer>
#include <QList>
#include <QProcess>

class GpuMonitor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(double gpuUsage READ gpuUsage NOTIFY gpuDataChanged)
    Q_PROPERTY(double gpuMemoryUsage READ gpuMemoryUsage NOTIFY gpuDataChanged)
    Q_PROPERTY(QString gpuName READ gpuName NOTIFY gpuDataChanged)
    Q_PROPERTY(QList<double> usageHistory READ usageHistory NOTIFY gpuDataChanged)

public:
    explicit GpuMonitor(QObject *parent = nullptr);

    double gpuUsage() const { return m_gpuUsage; }
    double gpuMemoryUsage() const { return m_gpuMemoryUsage; }
    QString gpuName() const { return m_gpuName; }
    QList<double> usageHistory() const { return m_usageHistory; }

signals:
    void gpuDataChanged();

private slots:
    void refreshData();

private:
    void readGpuStats();
    void readGpuFromNvidia();
    void readGpuFromAmd();
    void readGpuFromIntel();

    QTimer *m_timer;
    double m_gpuUsage = 0.0;
    double m_gpuMemoryUsage = 0.0;
    QString m_gpuName;
    QList<double> m_usageHistory;
    int m_maxHistoryPoints = 60;
};

#endif // GPUMONITOR_H
