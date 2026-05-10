#ifndef DISKMONITOR_H
#define DISKMONITOR_H

#include <QObject>
#include <QTimer>
#include <QList>
#include <QStringList>
#include <QHash>
#include <QPair>

struct DiskInfo {
    QString name;
    QString mountPoint;
    QString filesystem;
    long long totalSize = 0;
    long long usedSize = 0;
    double readSpeed = 0.0;
    double writeSpeed = 0.0;
    QList<double> readHistory;
    QList<double> writeHistory;
};

class DiskMonitor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QStringList diskNames READ diskNames NOTIFY diskListChanged)
    Q_PROPERTY(int diskCount READ diskCount NOTIFY diskListChanged)

public:
    explicit DiskMonitor(QObject *parent = nullptr);

    QStringList diskNames() const;
    int diskCount() const;

    Q_INVOKABLE QString diskName(int index) const;
    Q_INVOKABLE QString diskMountPoint(int index) const;
    Q_INVOKABLE QString diskFilesystem(int index) const;
    Q_INVOKABLE double diskTotalSize(int index) const;
    Q_INVOKABLE double diskUsedSize(int index) const;
    Q_INVOKABLE double diskUsagePercent(int index) const;
    Q_INVOKABLE double diskReadSpeed(int index) const;
    Q_INVOKABLE double diskWriteSpeed(int index) const;
    Q_INVOKABLE QList<double> diskReadHistory(int index) const;
    Q_INVOKABLE QList<double> diskWriteHistory(int index) const;

signals:
    void diskListChanged();
    void diskDataChanged();

private slots:
    void refreshData();

private:
    void readDiskList();
    void readDiskStats();

    QTimer *m_timer;
    QList<DiskInfo> m_disks;
    QHash<QString, QPair<long long, long long>> m_prevDiskStats;
    int m_maxHistoryPoints = 60;
};

#endif // DISKMONITOR_H
