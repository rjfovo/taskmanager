import QtQuick 6.0
import QtQuick.Controls 6.0
import QtQuick.Layouts 6.0
import FishUI 1.0 as FishUI

Item {
    id: root
    property var mgr

    // 列宽定义（像素精确）
    readonly property int colName: 180
    readonly property int colStatus: 70
    readonly property int colCpu: 100
    readonly property int colMemory: 100
    readonly property int colDisk: 100
    readonly property int colNetwork: 100
    readonly property int colPid: 70
    readonly property int colUser: 80
    readonly property int colThreads: 60

    // 计算每列的 x 起始位置
    readonly property int xName: 12
    readonly property int xStatus: xName + colName
    readonly property int xCpu: xStatus + colStatus
    readonly property int xMemory: xCpu + colCpu
    readonly property int xDisk: xMemory + colMemory
    readonly property int xNetwork: xDisk + colDisk
    readonly property int xPid: xNetwork + colNetwork
    readonly property int xUser: xPid + colPid
    readonly property int xThreads: xUser + colUser

    // 分割线颜色
    readonly property color borderColor: FishUI.Theme.darkMode ? "#333333" : "#D0D0D0"

    // 排序状态
    property string sortColumn: "cpu"
    property bool sortAscending: false

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // 汇总行 - 显示总占用
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            color: FishUI.Theme.darkMode ? "#1a1a2e" : "#F0F4FF"
            border.color: borderColor
            border.width: 1

            Item {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12

                Label {
                    x: 0
                    width: colName
                    height: parent.height
                    verticalAlignment: Text.AlignVCenter
                    text: qsTr("系统总计")
                    color: FishUI.Theme.textColor
                    font.pixelSize: 12
                    font.bold: true
                }

                Label {
                    x: xStatus - xName
                    width: colStatus
                    height: parent.height
                    verticalAlignment: Text.AlignVCenter
                    text: qsTr("总计")
                    color: FishUI.Theme.textColor
                    font.pixelSize: 11
                }

                Label {
                    x: xCpu - xName
                    width: colCpu
                    height: parent.height
                    verticalAlignment: Text.AlignVCenter
                    text: qsTr("CPU: %1%").arg(mgr ? mgr.totalCpuUsage.toFixed(1) : "0.0")
                    color: FishUI.Theme.blueColor
                    font.pixelSize: 11
                    font.bold: true
                }

                Label {
                    x: xMemory - xName
                    width: colMemory
                    height: parent.height
                    verticalAlignment: Text.AlignVCenter
                    text: qsTr("内存: %1%").arg(mgr ? mgr.totalMemoryUsage.toFixed(1) : "0.0")
                    color: FishUI.Theme.greenColor
                    font.pixelSize: 11
                    font.bold: true
                }

                Label {
                    x: xDisk - xName
                    width: colDisk
                    height: parent.height
                    verticalAlignment: Text.AlignVCenter
                    text: {
                        if (!mgr) return "磁盘: 0 B/s"
                        var readVal = mgr.totalDiskReadSpeed || 0
                        var writeVal = mgr.totalDiskWriteSpeed || 0
                        var val = readVal + writeVal
                        if (val < 1024) return qsTr("磁盘: %1 B/s").arg(val.toFixed(1))
                        if (val < 1048576) return qsTr("磁盘: %1 KB/s").arg((val / 1024).toFixed(1))
                        return qsTr("磁盘: %1 MB/s").arg((val / 1048576).toFixed(1))
                    }
                    color: FishUI.Theme.orangeColor
                    font.pixelSize: 11
                }

                Label {
                    x: xNetwork - xName
                    width: colNetwork
                    height: parent.height
                    verticalAlignment: Text.AlignVCenter
                    text: {
                        if (!mgr) return "网络: 0 B/s"
                        var downVal = mgr.totalNetworkDownloadSpeed || 0
                        var upVal = mgr.totalNetworkUploadSpeed || 0
                        var val = downVal + upVal
                        if (val < 1024) return qsTr("网络: %1 B/s").arg(val.toFixed(1))
                        if (val < 1048576) return qsTr("网络: %1 KB/s").arg((val / 1024).toFixed(1))
                        return qsTr("网络: %1 MB/s").arg((val / 1048576).toFixed(1))
                    }
                    color: FishUI.Theme.purpleColor
                    font.pixelSize: 11
                }

                // 列分割线
                Rectangle { x: xStatus - xName - 1; y: 4; width: 1; height: parent.height - 8; color: borderColor }
                Rectangle { x: xCpu - xName - 1; y: 4; width: 1; height: parent.height - 8; color: borderColor }
                Rectangle { x: xMemory - xName - 1; y: 4; width: 1; height: parent.height - 8; color: borderColor }
                Rectangle { x: xDisk - xName - 1; y: 4; width: 1; height: parent.height - 8; color: borderColor }
                Rectangle { x: xNetwork - xName - 1; y: 4; width: 1; height: parent.height - 8; color: borderColor }
                Rectangle { x: xPid - xName - 1; y: 4; width: 1; height: parent.height - 8; color: borderColor }
                Rectangle { x: xUser - xName - 1; y: 4; width: 1; height: parent.height - 8; color: borderColor }
                Rectangle { x: xThreads - xName - 1; y: 4; width: 1; height: parent.height - 8; color: borderColor }
            }
        }

        // 表头（可点击排序）
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 32
            color: FishUI.Theme.secondBackgroundColor

            Item {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12

                // 名称标题
                Item {
                    x: 0; width: colName; height: parent.height
                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTr("名称") + (sortColumn === "name" ? (sortAscending ? " ▲" : " ▼") : "")
                        color: sortColumn === "name" ? FishUI.Theme.highlightColor : FishUI.Theme.disabledTextColor
                        font.pixelSize: 12
                        font.bold: sortColumn === "name"
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (sortColumn === "name") sortAscending = !sortAscending
                            else { sortColumn = "name"; sortAscending = true }
                            if (mgr) mgr.sortByColumn("name", sortAscending)
                        }
                    }
                }

                // 状态标题
                Item {
                    x: xStatus - xName; width: colStatus; height: parent.height
                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTr("状态") + (sortColumn === "status" ? (sortAscending ? " ▲" : " ▼") : "")
                        color: sortColumn === "status" ? FishUI.Theme.highlightColor : FishUI.Theme.disabledTextColor
                        font.pixelSize: 12
                        font.bold: sortColumn === "status"
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (sortColumn === "status") sortAscending = !sortAscending
                            else { sortColumn = "status"; sortAscending = true }
                            if (mgr) mgr.sortByColumn("status", sortAscending)
                        }
                    }
                }

                // CPU标题
                Item {
                    x: xCpu - xName; width: colCpu; height: parent.height
                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTr("CPU") + (sortColumn === "cpu" ? (sortAscending ? " ▲" : " ▼") : "")
                        color: sortColumn === "cpu" ? FishUI.Theme.highlightColor : FishUI.Theme.disabledTextColor
                        font.pixelSize: 12
                        font.bold: sortColumn === "cpu"
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (sortColumn === "cpu") sortAscending = !sortAscending
                            else { sortColumn = "cpu"; sortAscending = true }
                            if (mgr) mgr.sortByColumn("cpu", sortAscending)
                        }
                    }
                }

                // 内存标题
                Item {
                    x: xMemory - xName; width: colMemory; height: parent.height
                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTr("内存") + (sortColumn === "memory" ? (sortAscending ? " ▲" : " ▼") : "")
                        color: sortColumn === "memory" ? FishUI.Theme.highlightColor : FishUI.Theme.disabledTextColor
                        font.pixelSize: 12
                        font.bold: sortColumn === "memory"
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (sortColumn === "memory") sortAscending = !sortAscending
                            else { sortColumn = "memory"; sortAscending = true }
                            if (mgr) mgr.sortByColumn("memory", sortAscending)
                        }
                    }
                }

                // 磁盘标题
                Item {
                    x: xDisk - xName; width: colDisk; height: parent.height
                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTr("磁盘") + (sortColumn === "disk" ? (sortAscending ? " ▲" : " ▼") : "")
                        color: sortColumn === "disk" ? FishUI.Theme.highlightColor : FishUI.Theme.disabledTextColor
                        font.pixelSize: 12
                        font.bold: sortColumn === "disk"
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (sortColumn === "disk") sortAscending = !sortAscending
                            else { sortColumn = "disk"; sortAscending = true }
                            if (mgr) mgr.sortByColumn("disk", sortAscending)
                        }
                    }
                }

                // 网络标题
                Item {
                    x: xNetwork - xName; width: colNetwork; height: parent.height
                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTr("网络") + (sortColumn === "network" ? (sortAscending ? " ▲" : " ▼") : "")
                        color: sortColumn === "network" ? FishUI.Theme.highlightColor : FishUI.Theme.disabledTextColor
                        font.pixelSize: 12
                        font.bold: sortColumn === "network"
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (sortColumn === "network") sortAscending = !sortAscending
                            else { sortColumn = "network"; sortAscending = true }
                            if (mgr) mgr.sortByColumn("network", sortAscending)
                        }
                    }
                }

                // PID标题
                Item {
                    x: xPid - xName; width: colPid; height: parent.height
                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTr("PID") + (sortColumn === "pid" ? (sortAscending ? " ▲" : " ▼") : "")
                        color: sortColumn === "pid" ? FishUI.Theme.highlightColor : FishUI.Theme.disabledTextColor
                        font.pixelSize: 12
                        font.bold: sortColumn === "pid"
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (sortColumn === "pid") sortAscending = !sortAscending
                            else { sortColumn = "pid"; sortAscending = true }
                            if (mgr) mgr.sortByColumn("pid", sortAscending)
                        }
                    }
                }

                // 用户标题
                Item {
                    x: xUser - xName; width: colUser; height: parent.height
                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTr("用户") + (sortColumn === "user" ? (sortAscending ? " ▲" : " ▼") : "")
                        color: sortColumn === "user" ? FishUI.Theme.highlightColor : FishUI.Theme.disabledTextColor
                        font.pixelSize: 12
                        font.bold: sortColumn === "user"
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (sortColumn === "user") sortAscending = !sortAscending
                            else { sortColumn = "user"; sortAscending = true }
                            if (mgr) mgr.sortByColumn("user", sortAscending)
                        }
                    }
                }

                // 线程标题
                Item {
                    x: xThreads - xName; width: colThreads; height: parent.height
                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTr("线程") + (sortColumn === "threads" ? (sortAscending ? " ▲" : " ▼") : "")
                        color: sortColumn === "threads" ? FishUI.Theme.highlightColor : FishUI.Theme.disabledTextColor
                        font.pixelSize: 12
                        font.bold: sortColumn === "threads"
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (sortColumn === "threads") sortAscending = !sortAscending
                            else { sortColumn = "threads"; sortAscending = true }
                            if (mgr) mgr.sortByColumn("threads", sortAscending)
                        }
                    }
                }

                // 列分割线
                Rectangle { x: xStatus - xName - 1; y: 4; width: 1; height: parent.height - 8; color: borderColor }
                Rectangle { x: xCpu - xName - 1; y: 4; width: 1; height: parent.height - 8; color: borderColor }
                Rectangle { x: xMemory - xName - 1; y: 4; width: 1; height: parent.height - 8; color: borderColor }
                Rectangle { x: xDisk - xName - 1; y: 4; width: 1; height: parent.height - 8; color: borderColor }
                Rectangle { x: xNetwork - xName - 1; y: 4; width: 1; height: parent.height - 8; color: borderColor }
                Rectangle { x: xPid - xName - 1; y: 4; width: 1; height: parent.height - 8; color: borderColor }
                Rectangle { x: xUser - xName - 1; y: 4; width: 1; height: parent.height - 8; color: borderColor }
                Rectangle { x: xThreads - xName - 1; y: 4; width: 1; height: parent.height - 8; color: borderColor }
            }
        }

        // 分隔线
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: borderColor
        }

        // 进程列表
        ListView {
            id: listView
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: mgr
            delegate: ProcessItem {
                width: listView.width
                processData: model
                mgr: root.mgr
                // 传递列宽和位置
                colName: root.colName
                colStatus: root.colStatus
                colCpu: root.colCpu
                colMemory: root.colMemory
                colDisk: root.colDisk
                colNetwork: root.colNetwork
                colPid: root.colPid
                colUser: root.colUser
                colThreads: root.colThreads
                xName: root.xName
                xStatus: root.xStatus
                xCpu: root.xCpu
                xMemory: root.xMemory
                xDisk: root.xDisk
                xNetwork: root.xNetwork
                xPid: root.xPid
                xUser: root.xUser
                xThreads: root.xThreads
                borderColor: root.borderColor
            }

            ScrollBar.vertical: ScrollBar {
                active: true
            }

            Label {
                anchors.centerIn: parent
                text: qsTr("正在获取进程信息...")
                color: FishUI.Theme.disabledTextColor
                visible: listView.count === 0
            }
        }

        // 底部状态栏
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 28
            color: FishUI.Theme.secondBackgroundColor

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 16

                Label {
                    text: qsTr("进程: %1").arg(mgr ? mgr.totalProcessCount : 0)
                    color: FishUI.Theme.disabledTextColor
                    font.pixelSize: 11
                }
                Label {
                    text: qsTr("CPU: %1%").arg(mgr ? mgr.totalCpuUsage.toFixed(1) : "0.0")
                    color: FishUI.Theme.disabledTextColor
                    font.pixelSize: 11
                }
                Label {
                    text: qsTr("内存: %1%").arg(mgr ? mgr.totalMemoryUsage.toFixed(1) : "0.0")
                    color: FishUI.Theme.disabledTextColor
                    font.pixelSize: 11
                }
                Item { Layout.fillWidth: true }
            }
        }
    }

    // 进程详情对话框
    Dialog {
        id: processDetailDialog
        title: qsTr("进程属性")
        standardButtons: Dialog.Close
        modal: true
        width: 420
        height: 380
        x: (parent.width - width) / 2
        y: (parent.height - height) / 2

        property var processData

        function showProcess(data) {
            processData = data
            open()
        }

        contentItem: Rectangle {
            color: FishUI.Theme.backgroundColor
            radius: 8

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 20
                spacing: 8

                // 名称
                RowLayout {
                    Layout.fillWidth: true
                    Label { text: qsTr("名称:"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 12; width: 80 }
                    Label { text: processDetailDialog.processData ? processDetailDialog.processData.displayName || processDetailDialog.processData.name : ""; color: FishUI.Theme.textColor; font.pixelSize: 12; font.bold: true }
                }

                // PID
                RowLayout {
                    Layout.fillWidth: true
                    Label { text: qsTr("PID:"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 12; width: 80 }
                    Label { text: processDetailDialog.processData ? processDetailDialog.processData.pid : ""; color: FishUI.Theme.textColor; font.pixelSize: 12 }
                }

                // 状态
                RowLayout {
                    Layout.fillWidth: true
                    Label { text: qsTr("状态:"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 12; width: 80 }
                    Label {
                        text: {
                            if (!processDetailDialog.processData) return ""
                            var s = processDetailDialog.processData.status || ""
                            if (s === "Running") return qsTr("运行中")
                            if (s === "Sleeping") return qsTr("休眠")
                            if (s === "Zombie") return qsTr("僵尸")
                            if (s === "Stopped") return qsTr("已停止")
                            if (s === "Dead") return qsTr("已死亡")
                            return s
                        }
                        color: FishUI.Theme.textColor; font.pixelSize: 12
                    }
                }

                // 用户
                RowLayout {
                    Layout.fillWidth: true
                    Label { text: qsTr("用户:"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 12; width: 80 }
                    Label { text: processDetailDialog.processData ? processDetailDialog.processData.user : ""; color: FishUI.Theme.textColor; font.pixelSize: 12 }
                }

                // CPU
                RowLayout {
                    Layout.fillWidth: true
                    Label { text: qsTr("CPU:"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 12; width: 80 }
                    Label { text: processDetailDialog.processData ? processDetailDialog.processData.cpuUsage.toFixed(1) + "%" : ""; color: FishUI.Theme.blueColor; font.pixelSize: 12; font.bold: true }
                }

                // 内存
                RowLayout {
                    Layout.fillWidth: true
                    Label { text: qsTr("内存:"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 12; width: 80 }
                    Label { text: processDetailDialog.processData ? processDetailDialog.processData.memoryUsage.toFixed(1) + "%" : ""; color: FishUI.Theme.greenColor; font.pixelSize: 12; font.bold: true }
                }

                // 线程
                RowLayout {
                    Layout.fillWidth: true
                    Label { text: qsTr("线程:"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 12; width: 80 }
                    Label { text: processDetailDialog.processData ? processDetailDialog.processData.threadCount : ""; color: FishUI.Theme.textColor; font.pixelSize: 12 }
                }

                // 句柄
                RowLayout {
                    Layout.fillWidth: true
                    Label { text: qsTr("句柄:"); color: FishUI.Theme.disabledTextColor; font.pixelSize: 12; width: 80 }
                    Label { text: processDetailDialog.processData ? processDetailDialog.processData.handleCount : ""; color: FishUI.Theme.textColor; font.pixelSize: 12 }
                }

                // 分隔线
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 1
                    color: FishUI.Theme.darkMode ? "#333333" : "#D0D0D0"
                    Layout.topMargin: 8
                    Layout.bottomMargin: 8
                }

                // 结束进程按钮
                Button {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 36
                    text: qsTr("结束进程")
                    highlighted: true
                    onClicked: {
                        if (mgr && processDetailDialog.processData) {
                            mgr.killProcess(processDetailDialog.processData.pid)
                            processDetailDialog.close()
                        }
                    }
                }
            }
        }
    }
}
