#ifndef PROCESSMANAGER_H
#define PROCESSMANAGER_H

#include <QObject>
#include <QAbstractListModel>
#include <QList>
#include <QProcess>
#include <QTimer>
#include <QFile>
#include <QHash>
#include <QRegularExpression>
#include <unistd.h>

struct ProcessInfo {
    int pid = 0;
    QString name;
    QString displayName;
    QString iconPath;
    QString status;
    QString user;
    double cpuUsage = 0.0;
    double memoryUsage = 0.0;
    double diskReadSpeed = 0.0;
    double diskWriteSpeed = 0.0;
    double networkDownloadSpeed = 0.0;
    double networkUploadSpeed = 0.0;
    bool isUserProcess = false;
    long memoryBytes = 0;
    int threadCount = 0;
    int handleCount = 0;
    long long uptime = 0;
};

class ProcessManager : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(double totalCpuUsage READ totalCpuUsage NOTIFY totalCpuUsageChanged)
    Q_PROPERTY(double totalMemoryUsage READ totalMemoryUsage NOTIFY totalMemoryUsageChanged)
    Q_PROPERTY(double totalDiskReadSpeed READ totalDiskReadSpeed NOTIFY totalDiskReadSpeedChanged)
    Q_PROPERTY(double totalDiskWriteSpeed READ totalDiskWriteSpeed NOTIFY totalDiskWriteSpeedChanged)
    Q_PROPERTY(double totalNetworkDownloadSpeed READ totalNetworkDownloadSpeed NOTIFY totalNetworkDownloadSpeedChanged)
    Q_PROPERTY(double totalNetworkUploadSpeed READ totalNetworkUploadSpeed NOTIFY totalNetworkUploadSpeedChanged)
    Q_PROPERTY(int totalProcessCount READ totalProcessCount NOTIFY processListChanged)
    Q_PROPERTY(int totalThreadCount READ totalThreadCount NOTIFY processListChanged)
    Q_PROPERTY(int totalHandleCount READ totalHandleCount NOTIFY processListChanged)

public:
    enum Roles {
        PidRole = Qt::UserRole + 1,
        NameRole,
        DisplayNameRole,
        IconPathRole,
        StatusRole,
        UserRole,
        CpuUsageRole,
        MemoryUsageRole,
        DiskReadSpeedRole,
        DiskWriteSpeedRole,
        NetworkDownloadSpeedRole,
        NetworkUploadSpeedRole,
        IsUserProcessRole,
        MemoryBytesRole,
        ThreadCountRole,
        HandleCountRole,
        UptimeRole
    };

    explicit ProcessManager(QObject *parent = nullptr);
    ~ProcessManager();

    // QAbstractListModel interface
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Properties
    double totalCpuUsage() const { return m_totalCpuUsage; }
    double totalMemoryUsage() const { return m_totalMemoryUsage; }
    double totalDiskReadSpeed() const { return m_totalDiskReadSpeed; }
    double totalDiskWriteSpeed() const { return m_totalDiskWriteSpeed; }
    double totalNetworkDownloadSpeed() const { return m_totalNetworkDownloadSpeed; }
    double totalNetworkUploadSpeed() const { return m_totalNetworkUploadSpeed; }
    int totalProcessCount() const { return m_processes.size(); }
    int totalThreadCount() const { return m_totalThreadCount; }
    int totalHandleCount() const { return m_totalHandleCount; }

    Q_INVOKABLE void killProcess(int pid);
    Q_INVOKABLE QString getProcessIcon(int pid);
    Q_INVOKABLE void sortByColumn(const QString &column, bool ascending);

signals:
    void totalCpuUsageChanged();
    void totalMemoryUsageChanged();
    void totalDiskReadSpeedChanged();
    void totalDiskWriteSpeedChanged();
    void totalNetworkDownloadSpeedChanged();
    void totalNetworkUploadSpeedChanged();
    void processListChanged();

private slots:
    void refreshProcessList();

private:
    void readProcStats();
    void readProcMemInfo();
    void readProcDiskStats();
    void readProcNetStats();
    void readProcessDetails(ProcessInfo &info);
    QString getProcessName(int pid);
    QString getProcessStatus(int pid);
    QString getProcessUser(int pid);
    long long getProcessUptime(int pid);
    int getProcessThreadCount(int pid);
    int getProcessHandleCount(int pid);
    long getProcessMemoryBytes(int pid);
    double calculateCpuUsage(int pid);
    double calculateMemoryUsage(long memBytes);
    QString findProcessIcon(const QString &name);
    QString findProcessIconFromCmdline(const QString &cmdline);

    QTimer *m_refreshTimer;
    QList<ProcessInfo> m_processes;

    // CPU stats
    double m_totalCpuUsage = 0.0;
    QHash<int, QPair<long long, long long>> m_prevCpuTimes;

    // Memory stats
    double m_totalMemoryUsage = 0.0;
    long m_totalMemory = 0;
    long m_availableMemory = 0;

    // Disk stats
    double m_totalDiskReadSpeed = 0.0;
    double m_totalDiskWriteSpeed = 0.0;
    QHash<QString, QPair<long long, long long>> m_prevDiskStats;

    // Per-process disk I/O tracking
    QHash<int, QPair<long long, long long>> m_prevDiskIO;

    // Network stats
    double m_totalNetworkDownloadSpeed = 0.0;
    double m_totalNetworkUploadSpeed = 0.0;
    QHash<QString, QPair<long long, long long>> m_prevNetStats;

    // Per-process network I/O tracking
    QHash<int, QPair<long long, long long>> m_prevNetIO;

    // System totals
    int m_totalThreadCount = 0;
    int m_totalHandleCount = 0;
    long long m_prevTotalCpuTime = 0;
    long long m_prevTotalCpuIdle = 0;
};

#endif // PROCESSMANAGER_H
