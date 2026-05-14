import QtQuick 6.0
import QtQuick.Controls 6.0
import QtQuick.Layouts 6.0
import FishUI 1.0 as FishUI

Rectangle {
    id: root
    property var dbusClient
    property var cpuInfoData: ({})

    color: FishUI.Theme.secondBackgroundColor
    radius: FishUI.Theme.mediumRadius
    border.color: FishUI.Theme.darkMode ? "#333333" : "#E0E0E0"
    border.width: 1

    // 计算 implicitHeight
    implicitHeight: cpuInfoColumn.implicitHeight + 32

    Timer {
        interval: 1000
        running: true
        repeat: true
        onTriggered: {
            if (!dbusClient) return
            try {
                var infoStr = dbusClient.getCpuInfo()
                if (infoStr && infoStr !== "{}") {
                    cpuInfoData = JSON.parse(infoStr)
                }
            } catch (e) {
                console.log("Error getting CPU info:", e)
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
        id: cpuInfoColumn
        anchors.fill: parent
        anchors.margins: 16
        spacing: 8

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

        // 分隔线
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: FishUI.Theme.darkMode ? "#333333" : "#E0E0E0"
        }

        // 信息网格
        Flow {
            Layout.fillWidth: true
            spacing: 4
            Layout.preferredHeight: childrenRect.height

            property var items: [
                [qsTr("基准速度:"), cpuInfoData.speedMHz ? (cpuInfoData.speedMHz / 1000).toFixed(2) + " GHz" : ""],
                [qsTr("插槽:"), "1"],
                [qsTr("内核:"), cpuInfoData.coreCount || ""],
                [qsTr("逻辑处理器:"), cpuInfoData.coreCount || ""],
                [qsTr("虚拟化:"), qsTr("已启用")],
                [qsTr("L1 缓存:"), formatBytes(cpuInfoData.l1Cache || 0)],
                [qsTr("L2 缓存:"), formatBytes(cpuInfoData.l2Cache || 0)],
                [qsTr("L3 缓存:"), formatBytes(cpuInfoData.l3Cache || 0)]
            ]

            Repeater {
                model: parent.items
                delegate: RowLayout {
                    width: (parent.width / 2) - 2
                    spacing: 8
                    Label {
                        text: modelData[0]
                        color: FishUI.Theme.disabledTextColor
                        font.pixelSize: 11
                    }
                    Label {
                        text: modelData[1]
                        color: FishUI.Theme.textColor
                        font.pixelSize: 11
                        Layout.fillWidth: true
                    }
                }
            }
        }

        // 分隔线
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: FishUI.Theme.darkMode ? "#333333" : "#E0E0E0"
        }

        // 实时信息
        Flow {
            Layout.fillWidth: true
            spacing: 4
            Layout.preferredHeight: childrenRect.height

            property var liveItems: [
                [qsTr("利用率"), (cpuInfoData.usage || 0).toFixed(1) + "%", FishUI.Theme.blueColor],
                [qsTr("速度"), cpuInfoData.speedMHz ? (cpuInfoData.speedMHz / 1000).toFixed(2) + " GHz" : "", FishUI.Theme.textColor],
                [qsTr("正常运行时间"), formatUptime(cpuInfoData.uptime || 0), FishUI.Theme.textColor],
                [qsTr("进程"), dbusClient ? dbusClient.totalProcessCount : "", FishUI.Theme.textColor],
                [qsTr("线程"), dbusClient ? dbusClient.totalThreadCount : "", FishUI.Theme.textColor],
                [qsTr("句柄"), dbusClient ? dbusClient.totalHandleCount : "", FishUI.Theme.textColor]
            ]

            Repeater {
                model: parent.liveItems
                delegate: RowLayout {
                    width: (parent.width / 2) - 2
                    spacing: 8
                    Label {
                        text: modelData[0]
                        color: FishUI.Theme.disabledTextColor
                        font.pixelSize: 11
                    }
                    Label {
                        text: modelData[1]
                        color: modelData[2]
                        font.pixelSize: 11
                        font.bold: modelData[2] === FishUI.Theme.blueColor
                        Layout.fillWidth: true
                    }
                }
            }
        }
    }
}
