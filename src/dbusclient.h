#ifndef DBUSCLIENT_H
#define DBUSCLIENT_H

#include <QObject>
#include <QDBusInterface>
#include <QDBusReply>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QTimer>
#include <QAbstractListModel>

/**
 * D-Bus 客户端 - 通过 D-Bus 与 taskmanagerd 守护进程通信
 * 普通用户通过此客户端获取系统监控数据
 */
class DBusClient : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(double totalCpuUsage READ totalCpuUsage NOTIFY dataChanged)
    Q_PROPERTY(double totalMemoryUsage READ totalMemoryUsage NOTIFY dataChanged)
    Q_PROPERTY(double totalDiskReadSpeed READ totalDiskReadSpeed NOTIFY dataChanged)
    Q_PROPERTY(double totalDiskWriteSpeed READ totalDiskWriteSpeed NOTIFY dataChanged)
    Q_PROPERTY(double totalNetworkDownloadSpeed READ totalNetworkDownloadSpeed NOTIFY dataChanged)
    Q_PROPERTY(double totalNetworkUploadSpeed READ totalNetworkUploadSpeed NOTIFY dataChanged)
    Q_PROPERTY(int totalProcessCount READ totalProcessCount NOTIFY dataChanged)
    Q_PROPERTY(int totalThreadCount READ totalThreadCount NOTIFY dataChanged)
    Q_PROPERTY(int totalHandleCount READ totalHandleCount NOTIFY dataChanged)

public:
    // 进程数据角色
    enum ProcessRoles {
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

    explicit DBusClient(QObject *parent = nullptr);
    ~DBusClient();

    // QAbstractListModel 接口
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    // 属性访问
    double totalCpuUsage() const { return m_totalCpuUsage; }
    double totalMemoryUsage() const { return m_totalMemoryUsage; }
    double totalDiskReadSpeed() const { return m_totalDiskReadSpeed; }
    double totalDiskWriteSpeed() const { return m_totalDiskWriteSpeed; }
    double totalNetworkDownloadSpeed() const { return m_totalNetworkDownloadSpeed; }
    double totalNetworkUploadSpeed() const { return m_totalNetworkUploadSpeed; }
    int totalProcessCount() const { return m_processes.size(); }
    int totalThreadCount() const { return m_totalThreadCount; }
    int totalHandleCount() const { return m_totalHandleCount; }

    // 排序
    Q_INVOKABLE void sortByColumn(const QString &column, bool ascending);

    // 获取历史数据（供 QML 调用）
    Q_INVOKABLE QString getCpuHistory();
    Q_INVOKABLE QString getPerCpuUsage();
    Q_INVOKABLE QString getMemoryHistory();
    Q_INVOKABLE QString getDiskHistory();
    Q_INVOKABLE QString getNetworkHistory();
    Q_INVOKABLE QString getGpuHistory();
    Q_INVOKABLE QString getCpuInfo();
    Q_INVOKABLE QString getMemoryInfo();
    Q_INVOKABLE QString getDiskInfo();
    Q_INVOKABLE QString getNetworkInfo();
    Q_INVOKABLE QString getGpuInfo();
    Q_INVOKABLE QString getUsers();
    Q_INVOKABLE QString getServices();
    Q_INVOKABLE bool startService(const QString &serviceName);
    Q_INVOKABLE bool stopService(const QString &serviceName);
    Q_INVOKABLE bool restartService(const QString &serviceName);

signals:
    void dataChanged();

private slots:
    void refreshData();

private:
    QDBusInterface *m_interface;
    QTimer *m_refreshTimer;

    // 进程数据
    struct ProcessData {
        int pid;
        QString name;
        QString displayName;
        QString iconPath;
        QString status;
        QString user;
        double cpuUsage;
        double memoryUsage;
        double diskReadSpeed;
        double diskWriteSpeed;
        double networkDownloadSpeed;
        double networkUploadSpeed;
        bool isUserProcess;
        long memoryBytes;
        int threadCount;
        int handleCount;
        long long uptime;
    };
    QList<ProcessData> m_processes;

    // 总计数据
    double m_totalCpuUsage = 0.0;
    double m_totalMemoryUsage = 0.0;
    double m_totalDiskReadSpeed = 0.0;
    double m_totalDiskWriteSpeed = 0.0;
    double m_totalNetworkDownloadSpeed = 0.0;
    double m_totalNetworkUploadSpeed = 0.0;
    int m_totalThreadCount = 0;
    int m_totalHandleCount = 0;

    // 排序状态（刷新后重新应用）
    QString m_sortColumn = "cpu";
    bool m_sortAscending = false;

    // 调用 D-Bus 方法
    QString callMethod(const QString &method);
};

#endif // DBUSCLIENT_H
