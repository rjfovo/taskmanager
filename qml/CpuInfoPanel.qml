import QtQuick 6.0
import QtQuick.Controls 6.0
import QtQuick.Layouts 6.0
import FishUI 1.0 as FishUI

Rectangle {
    id: root
    property var systemInfo
    property var performanceMonitor

    color: FishUI.Theme.secondBackgroundColor
    radius: FishUI.Theme.mediumRadius
    border.color: FishUI.Theme.darkMode ? "#333333" : "#E0E0E0"
    border.width: 1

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
            text: systemInfo ? systemInfo.cpuName : ""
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
            Label { text: systemInfo ? systemInfo.cpuBaseSpeed.toFixed(2) + " GHz" : ""; color: FishUI.Theme.textColor; font.pixelSize: 11 }

            Label { text: qsTr("插槽:"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: systemInfo ? systemInfo.cpuSockets : ""; color: FishUI.Theme.textColor; font.pixelSize: 11 }

            Label { text: qsTr("内核:"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: systemInfo ? systemInfo.cpuCores : ""; color: FishUI.Theme.textColor; font.pixelSize: 11 }

            Label { text: qsTr("逻辑处理器:"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: systemInfo ? systemInfo.cpuLogicalProcessors : ""; color: FishUI.Theme.textColor; font.pixelSize: 11 }

            Label { text: qsTr("虚拟化:"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: systemInfo && systemInfo.virtualizationEnabled ? qsTr("已启用") : qsTr("未启用"); color: FishUI.Theme.textColor; font.pixelSize: 11 }

            Label { text: qsTr("L1 缓存:"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: systemInfo ? systemInfo.l1Cache : ""; color: FishUI.Theme.textColor; font.pixelSize: 11 }

            Label { text: qsTr("L2 缓存:"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: systemInfo ? systemInfo.l2Cache : ""; color: FishUI.Theme.textColor; font.pixelSize: 11 }

            Label { text: qsTr("L3 缓存:"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: systemInfo ? systemInfo.l3Cache : ""; color: FishUI.Theme.textColor; font.pixelSize: 11 }
        }

        Item { height: 8 }

        // 实时信息
        GridLayout {
            columns: 2
            columnSpacing: 40
            rowSpacing: 4
            Layout.fillWidth: true

            Label { text: qsTr("利用率"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: systemInfo ? systemInfo.cpuUsage.toFixed(1) + "%" : ""; color: FishUI.Theme.blueColor; font.pixelSize: 11; font.bold: true }

            Label { text: qsTr("速度"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: systemInfo ? systemInfo.cpuSpeed.toFixed(2) + " GHz" : ""; color: FishUI.Theme.textColor; font.pixelSize: 11 }

            Label { text: qsTr("正常运行时间"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: systemInfo ? systemInfo.uptime : ""; color: FishUI.Theme.textColor; font.pixelSize: 11 }

            Label { text: qsTr("进程"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: systemInfo ? systemInfo.processCount : ""; color: FishUI.Theme.textColor; font.pixelSize: 11 }

            Label { text: qsTr("线程"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: systemInfo ? systemInfo.threadCount : ""; color: FishUI.Theme.textColor; font.pixelSize: 11 }

            Label { text: qsTr("句柄"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 11 }
            Label { text: systemInfo ? systemInfo.handleCount : ""; color: FishUI.Theme.textColor; font.pixelSize: 11 }
        }
    }
}
