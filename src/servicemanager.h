#ifndef SERVICEMANAGER_H
#define SERVICEMANAGER_H

#include <QObject>
#include <QAbstractListModel>
#include <QList>
#include <QTimer>
#include <QProcess>

struct ServiceInfo {
    QString name;
    QString description;
    QString status;
    int pid = 0;
    bool isEnabled = false;
};

class ServiceManager : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int serviceCount READ serviceCount NOTIFY serviceListChanged)

public:
    enum Roles {
        NameRole = Qt::UserRole + 1,
        DescriptionRole,
        StatusRole,
        PidRole,
        IsEnabledRole
    };

    explicit ServiceManager(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    int serviceCount() const { return m_services.size(); }

    Q_INVOKABLE void startService(int index);
    Q_INVOKABLE void stopService(int index);
    Q_INVOKABLE void restartService(int index);
    Q_INVOKABLE void enableService(int index);
    Q_INVOKABLE void disableService(int index);

signals:
    void serviceListChanged();
    void serviceActionCompleted(const QString &message);

private slots:
    void refreshServices();

private:
    void readServices();

    QTimer *m_timer;
    QList<ServiceInfo> m_services;
};

#endif // SERVICEMANAGER_H
