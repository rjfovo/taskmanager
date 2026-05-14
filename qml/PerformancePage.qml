import QtQuick 6.0
import QtQuick.Controls 6.0
import QtQuick.Layouts 6.0
import FishUI 1.0 as FishUI

Item {
    id: root
    property var dbusClient

    // 历史数据 - 使用 ListModel 确保 QML 绑定正确触发
    property var cpuHistory: []
    property var memoryHistory: []
    property var diskReadHistory: []
    property var diskWriteHistory: []
    property var networkDownloadHistory: []
    property var networkUploadHistory: []
    property var gpuHistory: []

    property int maxHistoryPoints: 60

    // CPU 显示模式: "total" 或 "percore"
    property string cpuDisplayMode: "total"
    // 每个核心的历史数据
    property var perCoreHistories: ({})
    // 核心数量
    property int coreCount: 4

    // 当前值
    property real currentCpuValue: 0
    property real currentMemValue: 0
    property real currentDiskValue: 0
    property real currentNetValue: 0
    property real currentGpuValue: 0

    // 当前选中的性能子标签 (0=CPU, 1=内存, 2=磁盘, 3=网络, 4=GPU)
    property int currentPerfTab: 0

    // 侧边栏迷你图颜色
    readonly property var sidebarColors: ["#4CAF50", "#2196F3", "#FF9800", "#9C27B0", "#E91E63"]
    readonly property var sidebarLabels: ["CPU", qsTr("内存"), qsTr("磁盘"), qsTr("网络"), "GPU"]

    // 获取核心数量
    function updateCoreCount() {
        try {
            if (dbusClient) {
                var perCpuStr = dbusClient.getPerCpuUsage()
                if (perCpuStr && perCpuStr !== "[]") {
                    var arr = JSON.parse(perCpuStr)
                    if (arr.length > 0) {
                        root.coreCount = arr.length
                    }
                }
            }
        } catch (e) {}
    }

    // 强制刷新所有图表
    function refreshAllCharts() {
        // 通过重新赋值触发 chartData 绑定更新
        var tmpCpu = root.cpuHistory.slice()
        root.cpuHistory = tmpCpu

        var tmpMem = root.memoryHistory.slice()
        root.memoryHistory = tmpMem

        var tmpDisk = root.diskReadHistory.slice()
        root.diskReadHistory = tmpDisk

        var tmpNet = root.networkDownloadHistory.slice()
        root.networkDownloadHistory = tmpNet

        var tmpGpu = root.gpuHistory.slice()
        root.gpuHistory = tmpGpu

        // 触发 perCoreHistories 变更
        var tmp = root.perCoreHistories
        root.perCoreHistories = ({})
        root.perCoreHistories = tmp
    }

    Timer {
        interval: 1500
        running: true
        repeat: true
        onTriggered: {
            if (!dbusClient) return

            try {
                // 获取总 CPU 使用率 - 通过 Q_PROPERTY 访问
                currentCpuValue = dbusClient.totalCpuUsage

                // 获取 CPU 历史
                var cpuHistoryStr = dbusClient.getCpuHistory()
                if (cpuHistoryStr && cpuHistoryStr !== "[]") {
                    var newCpu = JSON.parse(cpuHistoryStr)
                    if (newCpu.length > 0) {
                        root.cpuHistory = newCpu
                    }
                }

                // 获取内存历史
                currentMemValue = dbusClient.totalMemoryUsage
                var memHistoryStr = dbusClient.getMemoryHistory()
                if (memHistoryStr && memHistoryStr !== "[]") {
                    var newMem = JSON.parse(memHistoryStr)
                    if (newMem.length > 0) {
                        root.memoryHistory = newMem
                    }
                }

                // 获取磁盘速度
                var diskSpeedStr = dbusClient.getTotalDiskSpeed()
                if (diskSpeedStr) {
                    var parts = diskSpeedStr.split(",")
                    if (parts.length >= 2) {
                        currentDiskValue = (parseFloat(parts[0]) + parseFloat(parts[1])) / (1024 * 1024)
                    }
                }
                var diskHistoryStr = dbusClient.getDiskHistory()
                if (diskHistoryStr && diskHistoryStr !== "[]") {
                    var newDisk = JSON.parse(diskHistoryStr)
                    if (newDisk.length > 0) {
                        root.diskReadHistory = newDisk
                    }
                }

                // 获取网络速度
                var netSpeedStr = dbusClient.getTotalNetworkSpeed()
                if (netSpeedStr) {
                    var netParts = netSpeedStr.split(",")
                    if (netParts.length >= 2) {
                        currentNetValue = (parseFloat(netParts[0]) + parseFloat(netParts[1])) / (1024 * 1024)
                    }
                }
                var netHistoryStr = dbusClient.getNetworkHistory()
                if (netHistoryStr && netHistoryStr !== "[]") {
                    var newNet = JSON.parse(netHistoryStr)
                    if (newNet.length > 0) {
                        root.networkDownloadHistory = newNet
                    }
                }

                // 获取 GPU 历史
                var gpuHistoryStr = dbusClient.getGpuHistory()
                if (gpuHistoryStr && gpuHistoryStr !== "[]") {
                    var newGpu = JSON.parse(gpuHistoryStr)
                    if (newGpu.length > 0) {
                        root.gpuHistory = newGpu
                    }
                }

                // 获取每个核心的使用率
                var perCpuStr = dbusClient.getPerCpuUsage()
                if (perCpuStr && perCpuStr !== "[]") {
                    var perCpuArr = JSON.parse(perCpuStr)
                    // 更新核心数量
                    if (perCpuArr.length > 0 && perCpuArr.length !== root.coreCount) {
                        root.coreCount = perCpuArr.length
                    }
                    // 构建新的 perCoreHistories 对象
                    var newPerCore = ({})
                    for (var i = 0; i < perCpuArr.length; i++) {
                        var key = "core_" + i
                        var oldArr = root.perCoreHistories[key] || []
                        var newArr = oldArr.slice()
                        newArr.push(perCpuArr[i])
                        if (newArr.length > 60) {
                            newArr.shift()
                        }
                        newPerCore[key] = newArr
                    }
                    root.perCoreHistories = newPerCore
                }

                // 刷新所有图表
                sidebarCpuChart.refresh()
                sidebarMemChart.refresh()
                sidebarDiskChart.refresh()
                sidebarNetChart.refresh()
                sidebarGpuChart.refresh()
                totalCpuChart.refresh()
                memChart.refresh()
                diskChart.refresh()
                netChart.refresh()
                gpuChart.refresh()
            } catch (e) {
                console.log("Error parsing history data:", e)
            }
        }
    }

    // 性能页面 - 内部侧边栏布局
    RowLayout {
        anchors.fill: parent
        spacing: 0

        // ========== 性能侧边栏（迷你折线图） ==========
        Rectangle {
            Layout.preferredWidth: 200
            Layout.fillHeight: true
            color: FishUI.Theme.darkMode ? "#1a1a2e" : "#F0F2F5"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 8
                spacing: 4

                Label {
                    Layout.fillWidth: true
                    Layout.leftMargin: 8
                    Layout.topMargin: 4
                    text: qsTr("性能概览")
                    color: FishUI.Theme.textColor
                    font.pixelSize: 13
                    font.bold: true
                }

                // 分隔线
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 1
                    Layout.bottomMargin: 4
                    color: FishUI.Theme.darkMode ? "#2a2a3e" : "#D0D0D0"
                }

                // 5个迷你折线图，点击切换
                Repeater {
                    model: 5

                    delegate: Rectangle {
                        id: sidebarItem
                        property bool isActive: root.currentPerfTab === index
                        Layout.fillWidth: true
                        Layout.preferredHeight: 80
                        radius: 6
                        color: isActive ? (FishUI.Theme.darkMode ? "#3d3d5c" : "#FFFFFF") : "transparent"
                        border.width: isActive ? 1 : 0
                        border.color: isActive ? (FishUI.Theme.darkMode ? "#555577" : "#D0D0D0") : "transparent"

                        Behavior on color {
                            ColorAnimation { duration: 150 }
                        }

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 4
                            spacing: 2

                            // 标题行
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 4

                                Rectangle {
                                    Layout.preferredWidth: 8
                                    Layout.preferredHeight: 8
                                    radius: 4
                                    color: root.sidebarColors[index]
                                }

                                Label {
                                    text: root.sidebarLabels[index]
                                    color: root.sidebarColors[index]
                                    font.pixelSize: 11
                                    font.bold: true
                                }

                                Item { Layout.fillWidth: true }

                                Label {
                                    text: {
                                        if (index === 0) return root.currentCpuValue.toFixed(0) + "%"
                                        if (index === 1) return root.currentMemValue.toFixed(0) + "%"
                                        if (index === 2) return root.currentDiskValue.toFixed(1)
                                        if (index === 3) return root.currentNetValue.toFixed(1)
                                        return root.currentGpuValue.toFixed(0) + "%"
                                    }
                                    color: root.sidebarColors[index]
                                    font.pixelSize: 11
                                    font.bold: true
                                }
                            }

                            // 迷你折线图
                            ChartView {
                                id: sidebarChart
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                chartData: {
                                    if (index === 0) return root.cpuHistory
                                    if (index === 1) return root.memoryHistory
                                    if (index === 2) return root.diskReadHistory
                                    if (index === 3) return root.networkDownloadHistory
                                    return root.gpuHistory
                                }
                                lineColor: root.sidebarColors[index]
                                maxValue: 100
                                valueUnit: "%"
                                miniMode: true
                                showGrid: false
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            hoverEnabled: true
                            onEntered: {
                                if (!isActive)
                                    sidebarItem.color = FishUI.Theme.darkMode ? "#2a2a4a" : "#E8EAF0"
                            }
                            onExited: {
                                if (!isActive)
                                    sidebarItem.color = "transparent"
                            }
                            onClicked: {
                                root.currentPerfTab = index
                            }
                        }
                    }
                }

                Item { Layout.fillHeight: true }
            }
        }

        // 分隔线
        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: 1
            color: FishUI.Theme.darkMode ? "#2a2a3e" : "#D0D0D0"
        }

        // ========== 右侧详细显示 ==========
        StackLayout {
            id: perfStack
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: root.currentPerfTab

            // ========== CPU 页面 ==========
            ScrollView {
                clip: true
                contentWidth: availableWidth
                contentHeight: cpuContent.implicitHeight

                ColumnLayout {
                    id: cpuContent
                    width: parent.width
                    spacing: 8
                    anchors.margins: 8

                    // 切换按钮行
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        spacing: 8

                        Label {
                            text: qsTr("CPU 使用率")
                            color: FishUI.Theme.textColor
                            font.pixelSize: 13
                            font.bold: true
                        }

                        Item { Layout.fillWidth: true }

                        Rectangle {
                            id: cpuModeBtn
                            Layout.preferredWidth: 120
                            Layout.preferredHeight: 26
                            radius: 4
                            color: FishUI.Theme.darkMode ? "#3d3d5c" : "#E8EAF0"

                            Label {
                                anchors.centerIn: parent
                                text: root.cpuDisplayMode === "total" ? qsTr("总占用") : qsTr("每个核心")
                                color: FishUI.Theme.textColor
                                font.pixelSize: 11
                            }

                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    root.cpuDisplayMode = (root.cpuDisplayMode === "total") ? "percore" : "total"
                                    // 切换到 percore 时更新核心数量
                                    if (root.cpuDisplayMode === "percore") {
                                        root.updateCoreCount()
                                    }
                                }
                            }
                        }
                    }

                    // 总 CPU 图表
                    ChartView {
                        id: totalCpuChart
                        Layout.fillWidth: true
                        Layout.preferredHeight: 250
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        title: qsTr("CPU 使用率")
                        chartData: root.cpuHistory
                        lineColor: "#4CAF50"
                        maxValue: 100
                        valueUnit: "%"
                        currentValue: root.currentCpuValue
                        visible: root.cpuDisplayMode === "total"
                    }

                    // 每个核心的图表
                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        visible: root.cpuDisplayMode === "percore"
                        spacing: 8

                        Repeater {
                            model: root.coreCount

                            ChartView {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 150
                                title: qsTr("核心 ") + (index + 1)
                                chartData: root.perCoreHistories["core_" + index] || []
                                lineColor: {
                                    var colors = ["#4CAF50", "#2196F3", "#FF9800", "#9C27B0",
                                                  "#E91E63", "#00BCD4", "#FF5722", "#607D8B",
                                                  "#8BC34A", "#03A9F4", "#FFC107", "#795548",
                                                  "#CDDC39", "#009688", "#FF4081", "#536DFE"]
                                    return colors[index % colors.length]
                                }
                                maxValue: 100
                                valueUnit: "%"
                            }
                        }
                    }

                    // CPU 信息面板
                    CpuInfoPanel {
                        Layout.fillWidth: true
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        Layout.bottomMargin: 8
                        Layout.preferredHeight: 280
                        dbusClient: root.dbusClient
                    }
                }
            }

            // ========== 内存页面 ==========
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
                        id: memChart
                        Layout.fillWidth: true
                        Layout.preferredHeight: 250
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        title: qsTr("内存使用率")
                        chartData: root.memoryHistory
                        lineColor: "#2196F3"
                        maxValue: 100
                        valueUnit: "%"
                        currentValue: root.currentMemValue
                    }

                    MemoryInfoPanel {
                        Layout.fillWidth: true
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        Layout.bottomMargin: 8
                        Layout.preferredHeight: 200
                        dbusClient: root.dbusClient
                    }
                }
            }

            // ========== 磁盘页面 ==========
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
                        id: diskChart
                        Layout.fillWidth: true
                        Layout.preferredHeight: 250
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        title: qsTr("磁盘读写速度")
                        chartData: root.diskReadHistory
                        lineColor: "#FF9800"
                        maxValue: 100
                        valueUnit: "MB/s"
                        currentValue: root.currentDiskValue
                    }

                    DiskInfoPanel {
                        Layout.fillWidth: true
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        Layout.bottomMargin: 8
                        Layout.preferredHeight: 200
                        dbusClient: root.dbusClient
                    }
                }
            }

            // ========== 网络页面 ==========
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
                        id: netChart
                        Layout.fillWidth: true
                        Layout.preferredHeight: 250
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        title: qsTr("网络速度")
                        chartData: root.networkDownloadHistory
                        lineColor: "#9C27B0"
                        maxValue: 100
                        valueUnit: "MB/s"
                        currentValue: root.currentNetValue
                    }

                    NetworkInfoPanel {
                        Layout.fillWidth: true
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        Layout.bottomMargin: 8
                        Layout.preferredHeight: 200
                        dbusClient: root.dbusClient
                    }
                }
            }

            // ========== GPU 页面 ==========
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
                        id: gpuChart
                        Layout.fillWidth: true
                        Layout.preferredHeight: 250
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        title: qsTr("GPU 使用率")
                        chartData: root.gpuHistory
                        lineColor: "#E91E63"
                        maxValue: 100
                        valueUnit: "%"
                        currentValue: root.currentGpuValue
                    }

                    GpuInfoPanel {
                        Layout.fillWidth: true
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        Layout.bottomMargin: 8
                        Layout.preferredHeight: 200
                        dbusClient: root.dbusClient
                    }
                }
            }
        }
    }
}
