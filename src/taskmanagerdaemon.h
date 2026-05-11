#ifndef TASKMANAGERDAEMON_H
#define TASKMANAGERDAEMON_H

#include <QObject>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusVariant>
#include <QList>
#include <QHash>
#include <QFile>
#include <QTimer>
#include <QProcess>
#include <QRegularExpression>
#include <QDir>
#include <unistd.h>

/**
 * TaskManagerDaemon - 后台守护进程
 * 以 root 权限运行，通过 D-Bus 提供只读的系统监控数据
 * 
 * D-Bus 服务名: com.cutefishos.TaskManagerDaemon
 * D-Bus 对象路径: /com/cutefishos/TaskManagerDaemon
 * D-Bus 接口: com.cutefishos.TaskManagerDaemon
 */
class TaskManagerDaemon : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "com.cutefishos.TaskManagerDaemon")

public:
    explicit TaskManagerDaemon(QObject *parent = nullptr);
    ~TaskManagerDaemon();

    // 注册到 D-Bus
    bool registerService();

public slots:
    // ============ 进程管理 ============

    /**
     * 获取所有进程列表（JSON 格式）
     * 返回: JSON 字符串数组，每个元素包含 pid, name, user, cpu, memory, disk, network 等
     */
    QString getAllProcesses();

    /**
     * 获取系统总 CPU 使用率 (0-100)
     */
    double getTotalCpuUsage();

    /**
     * 获取系统总内存使用率 (0-100)
     */
    double getTotalMemoryUsage();

    /**
     * 获取系统总磁盘读写速度 (bytes/s)
     * 返回: "readSpeed,writeSpeed"
     */
    QString getTotalDiskSpeed();

    /**
     * 获取系统总网络速度 (bytes/s)
     * 返回: "downloadSpeed,uploadSpeed"
     */
    QString getTotalNetworkSpeed();

    /**
     * 获取总进程数
     */
    int getTotalProcessCount();

    /**
     * 获取总线程数
     */
    int getTotalThreadCount();

    /**
     * 获取总句柄数
     */
    int getTotalHandleCount();

    // ============ 性能监控 ============

    /**
     * 获取 CPU 历史数据（最近60秒，每秒一个点）
     * 返回: JSON 字符串数组
     */
    QString getCpuHistory();

    /**
     * 获取每个 CPU 核心的使用率
     * 返回: JSON 字符串数组
     */
    QString getPerCpuUsage();

    /**
     * 获取内存历史数据
     * 返回: JSON 字符串数组
     */
    QString getMemoryHistory();

    /**
     * 获取磁盘历史数据
     * 返回: JSON 字符串，包含每个磁盘的历史
     */
    QString getDiskHistory();

    /**
     * 获取网络历史数据
     * 返回: JSON 字符串，包含网络历史
     */
    QString getNetworkHistory();

    /**
     * 获取 GPU 历史数据
     * 返回: JSON 字符串
     */
    QString getGpuHistory();

    // ============ 系统信息 ============

    /**
     * 获取 CPU 信息
     * 返回: JSON 字符串
     */
    QString getCpuInfo();

    /**
     * 获取内存信息
     * 返回: JSON 字符串
     */
    QString getMemoryInfo();

    /**
     * 获取磁盘信息
     * 返回: JSON 字符串数组
     */
    QString getDiskInfo();

    /**
     * 获取网络接口信息
     * 返回: JSON 字符串数组
     */
    QString getNetworkInfo();

    /**
     * 获取 GPU 信息
     * 返回: JSON 字符串
     */
    QString getGpuInfo();

    // ============ 用户管理 ============

    /**
     * 获取当前登录用户列表
     * 返回: JSON 字符串数组
     */
    QString getUsers();

    // ============ 服务管理 ============

    /**
     * 获取系统服务列表
     * 返回: JSON 字符串数组
     */
    QString getServices();

    /**
     * 启动服务
     */
    bool startService(const QString &serviceName);

    /**
     * 停止服务
     */
    bool stopService(const QString &serviceName);

    /**
     * 重启服务
     */
    bool restartService(const QString &serviceName);

signals:
    void dataUpdated();

private slots:
    void refreshAll();

private:
    // 进程信息结构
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

    // 数据读取方法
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

    // 历史数据
    void appendHistory(QList<double> &history, double value);

    // 工具方法
    QString processInfoToJson(const ProcessInfo &info);
    QStringList getCurrentUsers();
    QString findProcessIcon(const QString &name);

    QTimer *m_refreshTimer;

    // 进程列表
    QList<ProcessInfo> m_processes;

    // CPU 统计
    double m_totalCpuUsage = 0.0;
    QList<double> m_cpuHistory;
    QHash<int, QPair<long long, long long>> m_prevCpuTimes;
    long long m_prevTotalCpuTime = 0;
    long long m_prevTotalCpuIdle = 0;

    // 每个核心的 CPU 使用率
    QList<double> m_perCpuUsage;
    QList<QPair<long long, long long>> m_prevPerCpuTimes;

    // 内存统计
    double m_totalMemoryUsage = 0.0;
    QList<double> m_memoryHistory;
    long m_totalMemory = 0;
    long m_availableMemory = 0;

    // 磁盘统计
    double m_totalDiskReadSpeed = 0.0;
    double m_totalDiskWriteSpeed = 0.0;
    QList<double> m_diskHistory;
    QHash<QString, QPair<long long, long long>> m_prevDiskStats;
    QHash<int, QPair<long long, long long>> m_prevDiskIO;

    // 网络统计
    double m_totalNetworkDownloadSpeed = 0.0;
    double m_totalNetworkUploadSpeed = 0.0;
    QList<double> m_networkHistory;
    QHash<QString, QPair<long long, long long>> m_prevNetStats;
    QHash<int, QPair<long long, long long>> m_prevNetIO;

    // GPU 统计
    double m_gpuUsage = 0.0;
    QList<double> m_gpuHistory;

    // 系统总计
    int m_totalThreadCount = 0;
    int m_totalHandleCount = 0;
    int m_cpuCoreCount = 0;
    double m_systemUptime = 0.0;

    // 磁盘信息缓存
    struct DiskInfo {
        QString name;
        QString mountPoint;
        QString fsType;
        long long totalBytes = 0;
        long long usedBytes = 0;
        double readSpeed = 0.0;
        double writeSpeed = 0.0;
    };
    QList<DiskInfo> m_diskInfos;

    // 网络接口信息缓存
    struct NetInfo {
        QString name;
        double downloadSpeed = 0.0;
        double uploadSpeed = 0.0;
    };
    QList<NetInfo> m_netInfos;

    // GPU 信息
    QString m_gpuName;
    double m_gpuMemoryTotal = 0;
    double m_gpuMemoryUsed = 0;
};

#endif // TASKMANAGERDAEMON_H
