import QtQuick 6.0
import QtQuick.Controls 6.0
import QtQuick.Layouts 6.0
import FishUI 1.0 as FishUI

Item {
    id: root
    property var perfMon
    property var sysInfo
    property var diskMon
    property var netMon
    property var gpuMon

    // 历史数据
    property var cpuHistory: []
    property var memoryHistory: []
    property var diskReadHistory: []
    property var diskWriteHistory: []
    property var networkDownloadHistory: []
    property var networkUploadHistory: []
    property var gpuHistory: []

    property int maxHistoryPoints: 60

    Timer {
        interval: 2000
        running: true
        repeat: true
        onTriggered: {
            // CPU 历史 - 从 sysInfo 获取
            if (sysInfo) {
                cpuHistory.push(sysInfo.cpuUsage || 0)
                if (cpuHistory.length > maxHistoryPoints)
                    cpuHistory.shift()
            }

            // 内存历史 - 从 sysInfo 获取 totalMemory
            if (sysInfo) {
                memoryHistory.push(sysInfo.totalMemory || 0)
                if (memoryHistory.length > maxHistoryPoints)
                    memoryHistory.shift()
            }

            // 磁盘历史 - 使用 diskMon 的 Q_INVOKABLE 方法
            if (diskMon) {
                var totalRead = 0
                var totalWrite = 0
                for (var i = 0; i < (diskMon.diskCount || 0); i++) {
                    totalRead += diskMon.diskReadSpeed(i) || 0
                    totalWrite += diskMon.diskWriteSpeed(i) || 0
                }
                diskReadHistory.push(totalRead)
                diskWriteHistory.push(totalWrite)
                if (diskReadHistory.length > maxHistoryPoints)
                    diskReadHistory.shift()
                if (diskWriteHistory.length > maxHistoryPoints)
                    diskWriteHistory.shift()
            }

            // 网络历史
            if (netMon) {
                networkDownloadHistory.push(netMon.downloadSpeed || 0)
                networkUploadHistory.push(netMon.uploadSpeed || 0)
                if (networkDownloadHistory.length > maxHistoryPoints)
                    networkDownloadHistory.shift()
                if (networkUploadHistory.length > maxHistoryPoints)
                    networkUploadHistory.shift()
            }

            // GPU 历史
            if (gpuMon) {
                gpuHistory.push(gpuMon.gpuUsage || 0)
                if (gpuHistory.length > maxHistoryPoints)
                    gpuHistory.shift()
            }
        }
    }

    ScrollView {
        anchors.fill: parent
        anchors.margins: 12
        clip: true

        ColumnLayout {
            width: parent.width
            spacing: 12

            // CPU 区域
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8

                ChartView {
                    id: cpuChart
                    Layout.fillWidth: true
                    Layout.preferredHeight: 200
                    title: qsTr("CPU")
                    lineColor: FishUI.Theme.blueColor
                    currentValue: sysInfo ? (sysInfo.cpuUsage || 0) : 0
                    valueUnit: "%"
                    historyData: cpuHistory
                }

                CpuInfoPanel {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 320
                    systemInfo: root.sysInfo
                    performanceMonitor: root.perfMon
                }
            }

            // 内存区域
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8

                ChartView {
                    id: memoryChart
                    Layout.fillWidth: true
                    Layout.preferredHeight: 200
                    title: qsTr("内存")
                    lineColor: FishUI.Theme.greenColor
                    currentValue: sysInfo ? (sysInfo.totalMemory || 0) : 0
                    valueUnit: "%"
                    historyData: memoryHistory
                }

                MemoryInfoPanel {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 200
                    performanceMonitor: root.perfMon
                    systemInfo: root.sysInfo
                }
            }

            // 磁盘区域
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8

                ChartView {
                    id: diskChart
                    Layout.fillWidth: true
                    Layout.preferredHeight: 200
                    title: qsTr("磁盘读写")
                    lineColor: FishUI.Theme.orangeColor
                    currentValue: diskReadHistory.length > 0 ? diskReadHistory[diskReadHistory.length - 1] : 0
                    valueUnit: " B/s"
                    valueDecimals: 0
                    historyData: diskReadHistory
                }

                DiskInfoPanel {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 200
                    diskMonitor: root.diskMon
                }
            }

            // 网络区域
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8

                ChartView {
                    id: networkChart
                    Layout.fillWidth: true
                    Layout.preferredHeight: 200
                    title: qsTr("网络")
                    lineColor: FishUI.Theme.blueColor
                    currentValue: networkDownloadHistory.length > 0 ? networkDownloadHistory[networkDownloadHistory.length - 1] : 0
                    valueUnit: " B/s"
                    valueDecimals: 0
                    historyData: networkDownloadHistory
                }

                NetworkInfoPanel {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 200
                    networkMonitor: root.netMon
                }
            }

            // GPU 区域
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8

                ChartView {
                    id: gpuChart
                    Layout.fillWidth: true
                    Layout.preferredHeight: 200
                    title: qsTr("GPU")
                    lineColor: FishUI.Theme.purpleColor
                    currentValue: gpuMon ? (gpuMon.gpuUsage || 0) : 0
                    valueUnit: "%"
                    historyData: gpuHistory
                }

                GpuInfoPanel {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 200
                    gpuMonitor: root.gpuMon
                }
            }

            // 底部留白
            Item { height: 20 }
        }
    }
}
