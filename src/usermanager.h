#ifndef USERMANAGER_H
#define USERMANAGER_H

#include <QObject>
#include <QAbstractListModel>
#include <QList>
#include <QTimer>

struct UserProcessInfo {
    int pid = 0;
    QString name;
    double cpuUsage = 0.0;
    double memoryUsage = 0.0;
    double diskUsage = 0.0;
    double networkUsage = 0.0;
};

struct UserInfo {
    QString username;
    QString displayName;
    bool isActive = false;
    double cpuUsage = 0.0;
    double memoryUsage = 0.0;
    double diskUsage = 0.0;
    double networkUsage = 0.0;
    QList<UserProcessInfo> processes;
};

class UserManager : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int userCount READ userCount NOTIFY userListChanged)

public:
    enum Roles {
        UsernameRole = Qt::UserRole + 1,
        DisplayNameRole,
        IsActiveRole,
        CpuUsageRole,
        MemoryUsageRole,
        DiskUsageRole,
        NetworkUsageRole,
        ProcessCountRole
    };

    explicit UserManager(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    int userCount() const { return m_users.size(); }

    Q_INVOKABLE QString getUserName(int index) const;
    Q_INVOKABLE int getUserProcessCount(int index) const;
    Q_INVOKABLE double getUserCpuUsage(int index) const;
    Q_INVOKABLE double getUserMemoryUsage(int index) const;
    Q_INVOKABLE double getUserDiskUsage(int index) const;
    Q_INVOKABLE double getUserNetworkUsage(int index) const;

signals:
    void userListChanged();

private slots:
    void refreshUsers();

private:
    void readUserList();
    void readUserProcesses(UserInfo &user);

    QTimer *m_timer;
    QList<UserInfo> m_users;
};

#endif // USERMANAGER_H
