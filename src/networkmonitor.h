#ifndef NETWORKMONITOR_H
#define NETWORKMONITOR_H

#include <QObject>
#include <QTimer>
#include <QList>

class NetworkMonitor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(double downloadSpeed READ downloadSpeed NOTIFY networkDataChanged)
    Q_PROPERTY(double uploadSpeed READ uploadSpeed NOTIFY networkDataChanged)
    Q_PROPERTY(QList<double> downloadHistory READ downloadHistory NOTIFY networkDataChanged)
    Q_PROPERTY(QList<double> uploadHistory READ uploadHistory NOTIFY networkDataChanged)

public:
    explicit NetworkMonitor(QObject *parent = nullptr);

    double downloadSpeed() const { return m_downloadSpeed; }
    double uploadSpeed() const { return m_uploadSpeed; }
    QList<double> downloadHistory() const { return m_downloadHistory; }
    QList<double> uploadHistory() const { return m_uploadHistory; }

signals:
    void networkDataChanged();

private slots:
    void refreshData();

private:
    void readNetworkStats();

    QTimer *m_timer;
    double m_downloadSpeed = 0.0;
    double m_uploadSpeed = 0.0;
    QList<double> m_downloadHistory;
    QList<double> m_uploadHistory;
    long long m_prevRxBytes = 0;
    long long m_prevTxBytes = 0;
    int m_maxHistoryPoints = 60;
};

#endif // NETWORKMONITOR_H
