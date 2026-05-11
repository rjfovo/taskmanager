import QtQuick 6.0
import QtQuick.Controls 6.0
import QtQuick.Layouts 6.0
import FishUI 1.0 as FishUI

Rectangle {
    id: root
    property var dbusClient

    color: FishUI.Theme.secondBackgroundColor
    radius: FishUI.Theme.mediumRadius
    border.color: FishUI.Theme.darkMode ? "#333333" : "#E0E0E0"
    border.width: 1

    property var diskInfoData: []

    Timer {
        interval: 2000
        running: true
        repeat: true
        onTriggered: {
            if (!dbusClient) return
            try {
                var infoStr = dbusClient.getDiskInfo()
                if (infoStr && infoStr !== "[]") {
                    diskInfoData = JSON.parse(infoStr)
                }
            } catch (e) {
                console.log("Error parsing disk info:", e)
            }
        }
    }

    function formatSpeed(bytesPerSec) {
        if (!bytesPerSec) return "0 B/s"
        if (bytesPerSec < 1024) return bytesPerSec.toFixed(1) + " B/s"
        if (bytesPerSec < 1048576) return (bytesPerSec / 1024).toFixed(1) + " KB/s"
        return (bytesPerSec / 1048576).toFixed(1) + " MB/s"
    }

    function formatBytes(bytes) {
        if (!bytes) return "0 GB"
        if (bytes < 1024) return bytes + " B"
        if (bytes < 1048576) return (bytes / 1024).toFixed(1) + " KB"
        if (bytes < 1073741824) return (bytes / 1048576).toFixed(1) + " MB"
        return (bytes / 1073741824).toFixed(1) + " GB"
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 6

        Label {
            text: qsTr("磁盘")
            color: FishUI.Theme.textColor
            font.pixelSize: 16
            font.bold: true
        }

        Item { height: 4 }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: diskInfoData.length
            delegate: Item {
                height: 80
                width: parent.width

                ColumnLayout {
                    anchors.fill: parent
                    anchors.rightMargin: 8
                    spacing: 4

                    Label {
                        text: diskInfoData[index] ? diskInfoData[index].name || "" : ""
                        color: FishUI.Theme.textColor
                        font.pixelSize: 12
                        font.bold: true
                    }

                    Label {
                        text: diskInfoData[index] ? (diskInfoData[index].mountPoint || "") : ""
                        color: FishUI.Theme.disabledTextColor
                        font.pixelSize: 10
                    }

                    // 磁盘使用率进度条
                    Rectangle {
                        Layout.fillWidth: true
                        height: 6
                        radius: 3
                        color: FishUI.Theme.darkMode ? "#444444" : "#E0E0E0"

                        Rectangle {
                            height: parent.height
                            width: {
                                var disk = diskInfoData[index]
                                if (!disk || !disk.totalBytes) return 0
                                return parent.width * Math.min(disk.usedBytes / disk.totalBytes, 1)
                            }
                            radius: 3
                            color: FishUI.Theme.blueColor
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 16

                        ColumnLayout {
                            spacing: 2
                            Label {
                                text: qsTr("读取:")
                                color: FishUI.Theme.disabledTextColor
                                font.pixelSize: 10
                            }
                            Label {
                                text: diskInfoData[index] ? formatSpeed(diskInfoData[index].readSpeed || 0) : "0 B/s"
                                color: FishUI.Theme.blueColor
                                font.pixelSize: 12
                                font.bold: true
                            }
                        }

                        ColumnLayout {
                            spacing: 2
                            Label {
                                text: qsTr("写入:")
                                color: FishUI.Theme.disabledTextColor
                                font.pixelSize: 10
                            }
                            Label {
                                text: diskInfoData[index] ? formatSpeed(diskInfoData[index].writeSpeed || 0) : "0 B/s"
                                color: FishUI.Theme.orangeColor
                                font.pixelSize: 12
                                font.bold: true
                            }
                        }

                        Item { Layout.fillWidth: true }

                        ColumnLayout {
                            spacing: 2
                            Label {
                                text: qsTr("已用/总:")
                                color: FishUI.Theme.disabledTextColor
                                font.pixelSize: 10
                            }
                            Label {
                                text: {
                                    var disk = diskInfoData[index]
                                    if (!disk) return ""
                                    return formatBytes(disk.usedBytes || 0) + " / " + formatBytes(disk.totalBytes || 0)
                                }
                                color: FishUI.Theme.textColor
                                font.pixelSize: 11
                            }
                        }
                    }
                }
            }

            Label {
                anchors.centerIn: parent
                text: qsTr("无磁盘信息")
                color: FishUI.Theme.disabledTextColor
                visible: diskInfoData.length === 0
            }
        }
    }
}
