#include <QFile>
#include <QTextStream>
#include <QDebug>
#include <QStringList>
#include <QRegularExpression>

int main() {
    QFile file("/proc/diskstats");
    qDebug() << "Opening file...";
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Failed to open:" << file.errorString();
        return 1;
    }
    qDebug() << "File opened successfully";
    qDebug() << "File size:" << file.size();
    
    // 尝试直接读取所有内容
    QByteArray allData = file.readAll();
    qDebug() << "Read all bytes:" << allData.size();
    qDebug() << "Content:" << allData.left(200);
    
    file.close();
    
    // 重新打开，用 QTextStream
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Failed to reopen";
        return 1;
    }
    
    QTextStream in(&file);
    qDebug() << "atEnd before read:" << in.atEnd();
    
    // 先读一行
    QString line = in.readLine();
    qDebug() << "First line:" << line;
    qDebug() << "atEnd after read:" << in.atEnd();
    
    int count = 0;
    while (!in.atEnd()) {
        line = in.readLine();
        QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        if (parts.size() < 14) continue;
        QString deviceName = parts[2];
        bool isPhysical = false;
        if (deviceName.startsWith("sd") || deviceName.startsWith("vd")) {
            isPhysical = deviceName.length() == 3 && deviceName[2].isLetter();
        }
        if (isPhysical) {
            qDebug() << "FOUND:" << deviceName;
            count++;
        }
    }
    qDebug() << "total physical disks:" << count;
    return 0;
}
