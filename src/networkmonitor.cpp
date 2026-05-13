#include "networkmonitor.h"
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>

NetworkMonitor::NetworkMonitor(QObject *parent)
    : QObject(parent)
{
    m_timer = new QTimer(this);
    m_timer->setInterval(1000);
    connect(m_timer, &QTimer::timeout, this, &NetworkMonitor::refreshData);
    m_timer->start();
}

void NetworkMonitor::refreshData()
{
    readNetworkStats();
}

void NetworkMonitor::readNetworkStats()
{
    QFile file("/proc/net/dev");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    QTextStream in(&file);
    in.readLine(); // Inter-|   Receive
    in.readLine(); //  face |bytes

    long long totalRx = 0;
    long long totalTx = 0;

    // /proc files have size 0, so atEnd() returns true immediately.
    // Use readLine() and check for null string instead.
    while (true) {
        QString line = in.readLine();
        if (line.isNull()) // end of file for /proc files
            break;
        line = line.trimmed();
        QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        if (parts.size() < 10)
            continue;

        QString iface = parts[0].replace(":", "");
        if (iface == "lo")
            continue;

        totalRx += parts[1].toLongLong();
        totalTx += parts[9].toLongLong();
    }
    file.close();

    if (m_prevRxBytes > 0) {
        m_downloadSpeed = static_cast<double>(totalRx - m_prevRxBytes);
        m_uploadSpeed = static_cast<double>(totalTx - m_prevTxBytes);

        m_downloadHistory.append(m_downloadSpeed);
        m_uploadHistory.append(m_uploadSpeed);

        if (m_downloadHistory.size() > m_maxHistoryPoints)
            m_downloadHistory.removeFirst();
        if (m_uploadHistory.size() > m_maxHistoryPoints)
            m_uploadHistory.removeFirst();

        emit networkDataChanged();
    }

    m_prevRxBytes = totalRx;
    m_prevTxBytes = totalTx;
}
