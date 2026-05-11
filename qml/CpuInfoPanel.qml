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

    // CPU 信息数据
    property var cpuInfoData: ({})

    Timer {
        interval: 2000
        running: true
        repeat: true
        onTriggered: {
            if (!dbusClient) return
            try {
                var infoStr = dbusClient.getCpuInfo()
                if (infoStr && infoStr !== "[]") {
                    cpuInfoData = JSON.parse(infoStr)
                }
            } catch (e) {
                console.log("Error parsing CPU info:", e)
            }
        }
    }

    function formatBytes(bytes) {
        if (!bytes) return "0 KB"
        if (bytes < 1024) return bytes + " B"
        if (bytes < 1048576) return (bytes / 1024).toFixed(0) + " KB"
        if (bytes < 1073741824) return (bytes / 1048576).toFixed(1) + " MB"
        return (bytes / 1073741824).toFixed(1) + " GB"
    }

    function formatUptime(seconds) {
        if (!seconds) return "0:00:00:00"
        var days = Math.floor(seconds / 86400)
        var hours = Math.floor((seconds % 86400) / 3600)
        var mins = Math.floor((seconds % 3600) / 60)
        var secs = Math.floor(seconds % 60)
        return days + ":" + String(hours).padStart(2, '0') + ":" + String(mins).padStart(2, '0') + ":" + String(secs).padStart(2, '0')
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 6

        Label {
            text: qsTr("CPU")
            color: FishUI.Theme.textColor
            font.pixelSize: 16
            font.bold: true
        }

        Label {
            text: cpuInfoData.modelName || ""
            color: FishUI.Theme.disabledTextColor
            font.pixelSize: 12
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }

        Item { height: 8 }

        // 信息网格
        GridLayout {
            columns: 2
            columnSpacing: 40
            rowSpacing: 4
            Layout.fillWidth: true

            Label { text: qsTr("基准速度:"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: cpuInfoData.speedMHz ? (cpuInfoData.speedMHz / 1000).toFixed(2) + " GHz" : ""; color: FishUI.Theme.textColor; font.pixelSize: 11 }

            Label { text: qsTr("插槽:"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: "1"; color: FishUI.Theme.textColor; font.pixelSize: 11 }

            Label { text: qsTr("内核:"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: cpuInfoData.coreCount || ""; color: FishUI.Theme.textColor; font.pixelSize: 11 }

            Label { text: qsTr("逻辑处理器:"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: cpuInfoData.coreCount || ""; color: FishUI.Theme.textColor; font.pixelSize: 11 }

            Label { text: qsTr("虚拟化:"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: qsTr("已启用"); color: FishUI.Theme.textColor; font.pixelSize: 11 }

            Label { text: qsTr("L1 缓存:"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: formatBytes(cpuInfoData.l1Cache || 0); color: FishUI.Theme.textColor; font.pixelSize: 11 }

            Label { text: qsTr("L2 缓存:"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: formatBytes(cpuInfoData.l2Cache || 0); color: FishUI.Theme.textColor; font.pixelSize: 11 }

            Label { text: qsTr("L3 缓存:"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: formatBytes(cpuInfoData.l3Cache || 0); color: FishUI.Theme.textColor; font.pixelSize: 11 }
        }

        Item { height: 8 }

        // 实时信息
        GridLayout {
            columns: 2
            columnSpacing: 40
            rowSpacing: 4
            Layout.fillWidth: true

            Label { text: qsTr("利用率"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: (cpuInfoData.usage || 0).toFixed(1) + "%"; color: FishUI.Theme.blueColor; font.pixelSize: 11; font.bold: true }

            Label { text: qsTr("速度"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: cpuInfoData.speedMHz ? (cpuInfoData.speedMHz / 1000).toFixed(2) + " GHz" : ""; color: FishUI.Theme.textColor; font.pixelSize: 11 }

            Label { text: qsTr("正常运行时间"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: formatUptime(cpuInfoData.uptime || 0); color: FishUI.Theme.textColor; font.pixelSize: 11 }

            Label { text: qsTr("进程"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: dbusClient ? dbusClient.totalProcessCount : ""; color: FishUI.Theme.textColor; font.pixelSize: 11 }

            Label { text: qsTr("线程"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: dbusClient ? dbusClient.totalThreadCount : ""; color: FishUI.Theme.textColor; font.pixelSize: 11 }

            Label { text: qsTr("句柄"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: dbusClient ? dbusClient.totalHandleCount : ""; color: FishUI.Theme.textColor; font.pixelSize: 11 }
        }
    }
}
