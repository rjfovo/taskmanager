import QtQuick 6.0
import QtQuick.Controls 6.0
import QtQuick.Layouts 6.0
import FishUI 1.0 as FishUI

Item {
    id: root
    property var dbusClient

    // 历史数据
    property var cpuHistory: []
    property var memoryHistory: []
    property var diskReadHistory: []
    property var diskWriteHistory: []
    property var networkDownloadHistory: []
    property var networkUploadHistory: []
    property var gpuHistory: []

    property int maxHistoryPoints: 60

    // 当前选中的性能标签
    property int currentPerfTab: 0

    Timer {
        interval: 2000
        running: true
        repeat: true
        onTriggered: {
            if (!dbusClient) return

            // 从 D-Bus 获取历史数据
            try {
                var cpuHistoryStr = dbusClient.getCpuHistory()
                if (cpuHistoryStr && cpuHistoryStr !== "[]") {
                    cpuHistory = JSON.parse(cpuHistoryStr)
                }

                var memHistoryStr = dbusClient.getMemoryHistory()
                if (memHistoryStr && memHistoryStr !== "[]") {
                    memoryHistory = JSON.parse(memHistoryStr)
                }

                var diskHistoryStr = dbusClient.getDiskHistory()
                if (diskHistoryStr && diskHistoryStr !== "[]") {
                    var diskArr = JSON.parse(diskHistoryStr)
                    // 磁盘历史是总速度 (MB/s)
                    diskReadHistory = diskArr
                    diskWriteHistory = diskArr.map(function(v) { return v * 0.3 })
                }

                var netHistoryStr = dbusClient.getNetworkHistory()
                if (netHistoryStr && netHistoryStr !== "[]") {
                    var netArr = JSON.parse(netHistoryStr)
                    networkDownloadHistory = netArr
                    networkUploadHistory = netArr.map(function(v) { return v * 0.5 })
                }

                var gpuHistoryStr = dbusClient.getGpuHistory()
                if (gpuHistoryStr && gpuHistoryStr !== "[]") {
                    gpuHistory = JSON.parse(gpuHistoryStr)
                }
            } catch (e) {
                console.log("Error parsing history data:", e)
            }
        }
    }

    // 性能标签页切换
    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        TabBar {
            id: perfTabBar
            Layout.fillWidth: true
            Layout.preferredHeight: 36

            background: Rectangle {
                color: FishUI.Theme.secondBackgroundColor
            }

            TabButton {
                text: qsTr("CPU")
                width: 80
                font.pixelSize: 12
            }
            TabButton {
                text: qsTr("内存")
                width: 80
                font.pixelSize: 12
            }
            TabButton {
                text: qsTr("磁盘")
                width: 80
                font.pixelSize: 12
            }
            TabButton {
                text: qsTr("网络")
                width: 80
                font.pixelSize: 12
            }
            TabButton {
                text: qsTr("GPU")
                width: 80
                font.pixelSize: 12
            }
        }

        StackLayout {
            id: perfStack
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: perfTabBar.currentIndex

            // CPU 页面
            ScrollView {
                id: cpuPage
                clip: true
                contentWidth: availableWidth
                contentHeight: cpuContent.implicitHeight

                ColumnLayout {
                    id: cpuContent
                    width: parent.width
                    spacing: 8
                    anchors.margins: 8

                    // CPU 图表
                    ChartView {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 200
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        chartTitle: qsTr("CPU 使用率")
                        chartData: cpuHistory
                        lineColor: "#4CAF50"
                        maxValue: 100
                        valueUnit: "%"
                    }

                    // CPU 信息面板
                    CpuInfoPanel {
                        Layout.fillWidth: true
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        dbusClient: root.dbusClient
                    }
                }
            }

            // 内存页面
            ScrollView {
                clip: true
                contentWidth: availableWidth
                contentHeight: memContent.implicitHeight

                ColumnLayout {
                    id: memContent
                    width: parent.width
                    spacing: 8
                    anchors.margins: 8

                    ChartView {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 200
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        chartTitle: qsTr("内存使用率")
                        chartData: memoryHistory
                        lineColor: "#2196F3"
                        maxValue: 100
                        valueUnit: "%"
                    }

                    MemoryInfoPanel {
                        Layout.fillWidth: true
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        dbusClient: root.dbusClient
                    }
                }
            }

            // 磁盘页面
            ScrollView {
                clip: true
                contentWidth: availableWidth
                contentHeight: diskContent.implicitHeight

                ColumnLayout {
                    id: diskContent
                    width: parent.width
                    spacing: 8
                    anchors.margins: 8

                    ChartView {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 200
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        chartTitle: qsTr("磁盘读写速度")
                        chartData: diskReadHistory
                        lineColor: "#FF9800"
                        maxValue: 100
                        valueUnit: "MB/s"
                    }

                    DiskInfoPanel {
                        Layout.fillWidth: true
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        dbusClient: root.dbusClient
                    }
                }
            }

            // 网络页面
            ScrollView {
                clip: true
                contentWidth: availableWidth
                contentHeight: netContent.implicitHeight

                ColumnLayout {
                    id: netContent
                    width: parent.width
                    spacing: 8
                    anchors.margins: 8

                    ChartView {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 200
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        chartTitle: qsTr("网络速度")
                        chartData: networkDownloadHistory
                        lineColor: "#9C27B0"
                        maxValue: 100
                        valueUnit: "MB/s"
                    }

                    NetworkInfoPanel {
                        Layout.fillWidth: true
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        dbusClient: root.dbusClient
                    }
                }
            }

            // GPU 页面
            ScrollView {
                clip: true
                contentWidth: availableWidth
                contentHeight: gpuContent.implicitHeight

                ColumnLayout {
                    id: gpuContent
                    width: parent.width
                    spacing: 8
                    anchors.margins: 8

                    ChartView {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 200
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        chartTitle: qsTr("GPU 使用率")
                        chartData: gpuHistory
                        lineColor: "#E91E63"
                        maxValue: 100
                        valueUnit: "%"
                    }

                    GpuInfoPanel {
                        Layout.fillWidth: true
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        dbusClient: root.dbusClient
                    }
                }
            }
        }
    }
}
