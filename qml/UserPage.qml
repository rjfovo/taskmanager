import QtQuick 6.0
import QtQuick.Controls 6.0
import QtQuick.Layouts 6.0
import FishUI 1.0 as FishUI

Item {
    id: root
    property var userMgr

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // 表头
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 32
            color: FishUI.Theme.secondBackgroundColor

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 0

                Label { text: qsTr("用户"); Layout.preferredWidth: 150; color: FishUI.Theme.disabledTextColor; font.pixelSize: 12 }
                Label { text: qsTr("状态"); Layout.preferredWidth: 80; color: FishUI.Theme.disabledTextColor; font.pixelSize: 12 }
                Label { text: qsTr("CPU"); Layout.preferredWidth: 90; color: FishUI.Theme.disabledTextColor; font.pixelSize: 12 }
                Label { text: qsTr("内存"); Layout.preferredWidth: 90; color: FishUI.Theme.disabledTextColor; font.pixelSize: 12 }
                Label { text: qsTr("磁盘"); Layout.preferredWidth: 90; color: FishUI.Theme.disabledTextColor; font.pixelSize: 12 }
                Label { text: qsTr("网络"); Layout.preferredWidth: 90; color: FishUI.Theme.disabledTextColor; font.pixelSize: 12 }
                Item { Layout.fillWidth: true }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: FishUI.Theme.darkMode ? "#333333" : "#E0E0E0"
        }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: userMgr
            delegate: Rectangle {
                height: 36
                width: parent.width
                color: {
                    if (mouseArea.containsMouse)
                        return FishUI.Theme.darkMode ? "#3d3d3d" : "#E8E8E8"
                    return "transparent"
                }

                Behavior on color { ColorAnimation { duration: 100 } }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 0

                    Label {
                        Layout.preferredWidth: 150
                        text: model.displayName || model.username || ""
                        color: FishUI.Theme.textColor
                        font.pixelSize: 12
                        font.bold: true
                    }

                    Label {
                        Layout.preferredWidth: 80
                        text: model.isActive ? qsTr("活跃") : qsTr("非活跃")
                        color: model.isActive ? FishUI.Theme.greenColor : FishUI.Theme.disabledTextColor
                        font.pixelSize: 11
                    }

                    Label {
                        Layout.preferredWidth: 90
                        text: (model.cpuUsage || 0).toFixed(1) + "%"
                        color: FishUI.Theme.textColor
                        font.pixelSize: 11
                    }

                    Label {
                        Layout.preferredWidth: 90
                        text: (model.memoryUsage || 0).toFixed(1) + "%"
                        color: FishUI.Theme.textColor
                        font.pixelSize: 11
                    }

                    Label {
                        Layout.preferredWidth: 90
                        text: {
                            var val = model.diskUsage || 0
                            if (val < 1024) return val.toFixed(1) + " B/s"
                            if (val < 1048576) return (val / 1024).toFixed(1) + " KB/s"
                            return (val / 1048576).toFixed(1) + " MB/s"
                        }
                        color: FishUI.Theme.textColor
                        font.pixelSize: 11
                    }

                    Label {
                        Layout.preferredWidth: 90
                        text: {
                            var val = model.networkUsage || 0
                            if (val < 1024) return val.toFixed(1) + " B/s"
                            if (val < 1048576) return (val / 1024).toFixed(1) + " KB/s"
                            return (val / 1048576).toFixed(1) + " MB/s"
                        }
                        color: FishUI.Theme.textColor
                        font.pixelSize: 11
                    }

                    Item { Layout.fillWidth: true }
                }

                Rectangle {
                    anchors.bottom: parent.bottom
                    anchors.left: parent.left
                    anchors.right: parent.right
                    height: 1
                    color: FishUI.Theme.darkMode ? "#2a2a2a" : "#F0F0F0"
                }

                MouseArea {
                    id: mouseArea
                    anchors.fill: parent
                    hoverEnabled: true
                    acceptedButtons: Qt.NoButton
                }
            }

            Label {
                anchors.centerIn: parent
                text: qsTr("正在获取用户信息...")
                color: FishUI.Theme.disabledTextColor
                visible: (userMgr ? userMgr.userCount : 0) === 0
            }

            ScrollBar.vertical: ScrollBar { active: true }
        }
    }
}
