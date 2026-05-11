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

    property var gpuInfoData: ({})

    Timer {
        interval: 2000
        running: true
        repeat: true
        onTriggered: {
            if (!dbusClient) return
            try {
                var infoStr = dbusClient.getGpuInfo()
                if (infoStr && infoStr !== "[]") {
                    gpuInfoData = JSON.parse(infoStr)
                }
            } catch (e) {
                console.log("Error parsing GPU info:", e)
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 6

        Label {
            text: qsTr("GPU")
            color: FishUI.Theme.textColor
            font.pixelSize: 16
            font.bold: true
        }

        Item { height: 4 }

        // GPU 使用率进度条
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Label {
                    text: qsTr("GPU 使用率")
                    color: FishUI.Theme.disabledTextColor
                    font.pixelSize: 11
                }

                Item { Layout.fillWidth: true }

                Label {
                    text: (gpuInfoData.usage || 0).toFixed(1) + "%"
                    color: FishUI.Theme.purpleColor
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
                    width: parent.width * Math.min((gpuInfoData.usage || 0) / 100.0, 1)
                    radius: 4
                    color: FishUI.Theme.purpleColor

                    Behavior on width {
                        NumberAnimation { duration: 500 }
                    }
                }
            }
        }

        Item { height: 8 }

        // GPU 详细信息
        GridLayout {
            columns: 2
            columnSpacing: 40
            rowSpacing: 4
            Layout.fillWidth: true

            Label { text: qsTr("GPU 名称"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: gpuInfoData.name || qsTr("未知"); color: FishUI.Theme.textColor; font.pixelSize: 11 }

            Label { text: qsTr("显存使用率"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label {
                text: {
                    if (gpuInfoData.memoryTotal && gpuInfoData.memoryTotal > 0) {
                        return (gpuInfoData.memoryUsed / gpuInfoData.memoryTotal * 100).toFixed(1) + "%"
                    }
                    return qsTr("未知")
                }
                color: FishUI.Theme.textColor
                font.pixelSize: 11
            }
        }

        Item { Layout.fillHeight: true }

        Label {
            text: qsTr("注意: GPU 信息需要 nvidia-smi 或 radeontop 支持")
            color: FishUI.Theme.disabledTextColor
            font.pixelSize: 10
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
    }
}
