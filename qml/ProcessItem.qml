import QtQuick 6.0
import QtQuick.Controls 6.0
import QtQuick.Layouts 6.0
import FishUI 1.0 as FishUI

Rectangle {
    id: root
    property var processData
    property var mgr

    // 列宽
    property int colName: 180
    property int colStatus: 70
    property int colCpu: 100
    property int colMemory: 100
    property int colDisk: 100
    property int colNetwork: 100
    property int colPid: 70
    property int colUser: 80
    property int colThreads: 60

    // 列 x 起始位置
    property int xName: 12
    property int xStatus: xName + colName
    property int xCpu: xStatus + colStatus
    property int xMemory: xCpu + colCpu
    property int xDisk: xMemory + colMemory
    property int xNetwork: xDisk + colDisk
    property int xPid: xNetwork + colNetwork
    property int xUser: xPid + colPid
    property int xThreads: xUser + colUser

    // 分割线颜色
    property color borderColor: FishUI.Theme.darkMode ? "#333333" : "#D0D0D0"

    height: 36

    // 用户进程和系统进程颜色区分
    color: {
        if (mouseArea.containsMouse) {
            return FishUI.Theme.darkMode ? "#3d3d3d" : "#E8E8E8"
        }
        if (processData && processData.isUserProcess !== undefined && processData.isUserProcess) {
            return FishUI.Theme.darkMode ? "#0a2a2a" : "#E8F5E9"
        }
        return "transparent"
    }

    Behavior on color {
        ColorAnimation { duration: 100 }
    }

    // 根据占用值返回颜色（正常→黄→橙→红）
    function usageColor(value, thresholdYellow, thresholdOrange, thresholdRed) {
        if (value >= thresholdRed) return "#E53935"  // 红色
        if (value >= thresholdOrange) return "#FB8C00"  // 橙色
        if (value >= thresholdYellow) return "#FDD835"  // 黄色
        return FishUI.Theme.textColor  // 正常色
    }

    // 使用精确 x 坐标定位每个字段
    Item {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12

        // 名称（带图标）
        Item {
            x: 0
            y: 0
            width: colName
            height: parent.height

            RowLayout {
                anchors.verticalCenter: parent.verticalCenter
                spacing: 6

                Rectangle {
                    width: 20
                    height: 20
                    radius: 4
                    color: FishUI.Theme.darkMode ? "#555555" : "#DDDDDD"
                    visible: processData && processData.iconPath !== ""

                    Image {
                        anchors.centerIn: parent
                        width: 16
                        height: 16
                        source: {
                            var path = processData ? processData.iconPath : ""
                            if (path.indexOf("file://") === 0)
                                return path
                            return "image://theme/" + path
                        }
                        sourceSize.width: 16
                        sourceSize.height: 16
                        fillMode: Image.PreserveAspectFit
                        asynchronous: true
                    }
                }

                Label {
                    text: processData ? processData.displayName || processData.name : ""
                    color: FishUI.Theme.textColor
                    font.pixelSize: 12
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
            }
        }

        // 状态
        Label {
            x: xStatus - xName
            y: 0
            width: colStatus
            height: parent.height
            verticalAlignment: Text.AlignVCenter
            text: {
                if (!processData) return ""
                var state = processData.status || ""
                if (state === "Running") return qsTr("运行中")
                if (state === "Sleeping") return qsTr("休眠")
                if (state === "DiskSleep") return qsTr("休眠")
                if (state === "Zombie") return qsTr("僵尸")
                if (state === "Stopped") return qsTr("已停止")
                if (state === "Dead") return qsTr("已死亡")
                return state
            }
            color: {
                if (!processData) return FishUI.Theme.textColor
                var state = processData.status || ""
                if (state === "Running") return FishUI.Theme.greenColor
                if (state === "Zombie") return FishUI.Theme.orangeColor
                if (state === "Stopped") return FishUI.Theme.redColor
                return FishUI.Theme.textColor
            }
            font.pixelSize: 11
        }

        // CPU - 颜色随占用变化
        Label {
            x: xCpu - xName
            y: 0
            width: colCpu
            height: parent.height
            verticalAlignment: Text.AlignVCenter
            text: (processData ? processData.cpuUsage : 0).toFixed(1) + "%"
            color: usageColor(processData ? processData.cpuUsage : 0, 30, 60, 90)
            font.pixelSize: 11
            font.bold: true
        }

        // 内存 - 颜色随占用变化
        Label {
            x: xMemory - xName
            y: 0
            width: colMemory
            height: parent.height
            verticalAlignment: Text.AlignVCenter
            text: {
                if (!processData) return "0.0 MB"
                var bytes = processData.memoryBytes || 0
                var tb = bytes / 1099511627776
                if (tb >= 1.0) return tb.toFixed(1) + " TB"
                var gb = bytes / 1073741824
                if (gb >= 1.0) return gb.toFixed(1) + " GB"
                var mb = bytes / 1048576
                if (mb < 0.1) return "0.0 MB"
                return mb.toFixed(1) + " MB"
            }
            color: usageColor(processData ? processData.memoryUsage : 0, 30, 60, 90)
            font.pixelSize: 11
            font.bold: true
        }

        // 磁盘 - 颜色随占用变化
        Label {
            x: xDisk - xName
            y: 0
            width: colDisk
            height: parent.height
            verticalAlignment: Text.AlignVCenter
            text: {
                if (!processData) return "0.0 MB/s"
                var val = processData.diskReadSpeed || 0
                var tb = val / 1099511627776
                if (tb >= 1.0) return tb.toFixed(1) + " TB/s"
                var gb = val / 1073741824
                if (gb >= 1.0) return gb.toFixed(1) + " GB/s"
                var mb = val / 1048576
                if (mb < 0.1) return "0.0 MB/s"
                return mb.toFixed(1) + " MB/s"
            }
            color: usageColor(processData ? (processData.diskReadSpeed + processData.diskWriteSpeed) / 1048576 : 0, 10, 50, 100)
            font.pixelSize: 11
        }

        // 网络 - 颜色随占用变化
        Label {
            x: xNetwork - xName
            y: 0
            width: colNetwork
            height: parent.height
            verticalAlignment: Text.AlignVCenter
            text: {
                if (!processData) return "0.0 Mbps"
                var val = processData.networkDownloadSpeed || 0
                var gbps = (val / 1073741824) * 8
                if (gbps >= 1.0) return gbps.toFixed(1) + " Gbps"
                var mbps = (val / 1048576) * 8
                if (mbps < 0.1) return "0.0 Mbps"
                return mbps.toFixed(1) + " Mbps"
            }
            color: usageColor(processData ? (processData.networkDownloadSpeed + processData.networkUploadSpeed) / 1048576 : 0, 1, 5, 10)
            font.pixelSize: 11
        }

        // PID
        Label {
            x: xPid - xName
            y: 0
            width: colPid
            height: parent.height
            verticalAlignment: Text.AlignVCenter
            text: processData ? processData.pid : ""
            color: FishUI.Theme.textColor
            font.pixelSize: 11
        }

        // 用户
        Label {
            x: xUser - xName
            y: 0
            width: colUser
            height: parent.height
            verticalAlignment: Text.AlignVCenter
            text: processData ? processData.user : ""
            color: FishUI.Theme.textColor
            font.pixelSize: 11
            elide: Text.ElideRight
        }

        // 线程
        Label {
            x: xThreads - xName
            y: 0
            width: colThreads
            height: parent.height
            verticalAlignment: Text.AlignVCenter
            text: processData ? processData.threadCount : ""
            color: FishUI.Theme.textColor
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

    // 行分隔线
    Rectangle {
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        height: 1
        color: FishUI.Theme.darkMode ? "#2a2a2a" : "#F0F0F0"
    }

    // 右键菜单
    Menu {
        id: contextMenu

        MenuItem {
            text: qsTr("结束进程")
            icon.name: "process-stop"
            onTriggered: {
                if (mgr && processData) {
                    mgr.killProcess(processData.pid)
                }
            }
        }

        MenuItem {
            text: qsTr("属性")
            icon.name: "document-properties"
            onTriggered: {
                if (processData) {
                    processDetailDialog.showProcess(processData)
                }
            }
        }
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.RightButton | Qt.LeftButton
        onClicked: function(mouse) {
            if (mouse.button === Qt.RightButton) {
                contextMenu.popup()
            }
        }
    }
}
