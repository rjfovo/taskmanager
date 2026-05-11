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

    property var memInfoData: ({})

    Timer {
        interval: 2000
        running: true
        repeat: true
        onTriggered: {
            if (!dbusClient) return
            try {
                var infoStr = dbusClient.getMemoryInfo()
                if (infoStr && infoStr !== "[]") {
                    memInfoData = JSON.parse(infoStr)
                }
            } catch (e) {
                console.log("Error parsing memory info:", e)
            }
        }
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
            text: qsTr("内存")
            color: FishUI.Theme.textColor
            font.pixelSize: 16
            font.bold: true
        }

        Item { height: 4 }

        // 内存使用率进度条
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Label {
                    text: qsTr("使用中")
                    color: FishUI.Theme.disabledTextColor
                    font.pixelSize: 11
                }

                Item { Layout.fillWidth: true }

                Label {
                    text: (memInfoData.usage || 0).toFixed(1) + "%"
                    color: FishUI.Theme.greenColor
                    font.pixelSize: 14
                    font.bold: true
                }
            }

            Rectangle {
                Layout.fillWidth: true
                height: 8
                radius: 4
                color: FishUI.Theme.darkMode ? "#444444" : "#E0E0E0"

                Rectangle {
                    height: parent.height
                    width: parent.width * Math.min((memInfoData.usage || 0) / 100.0, 1)
                    radius: 4
                    color: FishUI.Theme.greenColor

                    Behavior on width {
                        NumberAnimation { duration: 500 }
                    }
                }
            }
        }

        Item { height: 8 }

        // 内存详细信息
        GridLayout {
            columns: 2
            columnSpacing: 40
            rowSpacing: 4
            Layout.fillWidth: true

            Label { text: qsTr("总内存"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label {
                text: formatBytes(memInfoData.totalMemory || 0)
                color: FishUI.Theme.textColor
                font.pixelSize: 11
            }

            Label { text: qsTr("已使用"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label {
                text: formatBytes((memInfoData.totalMemory || 0) - (memInfoData.availableMemory || 0))
                color: FishUI.Theme.textColor
                font.pixelSize: 11
            }

            Label { text: qsTr("可用"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label {
                text: formatBytes(memInfoData.availableMemory || 0)
                color: FishUI.Theme.textColor
                font.pixelSize: 11
            }
        }
    }
}
