import QtQuick 6.0
import QtQuick.Controls 6.0
import QtQuick.Layouts 6.0
import FishUI 1.0 as FishUI

Item {
    id: root
    property var svcMgr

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

                Label { text: qsTr("名称"); Layout.preferredWidth: 200; color: FishUI.Theme.disabledTextColor; font.pixelSize: 12 }
                Label { text: qsTr("PID"); Layout.preferredWidth: 80; color: FishUI.Theme.disabledTextColor; font.pixelSize: 12 }
                Label { text: qsTr("描述"); Layout.preferredWidth: 300; color: FishUI.Theme.disabledTextColor; font.pixelSize: 12 }
                Label { text: qsTr("状态"); Layout.preferredWidth: 80; color: FishUI.Theme.disabledTextColor; font.pixelSize: 12 }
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
            model: svcMgr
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
                        Layout.preferredWidth: 200
                        text: model.name || ""
                        color: FishUI.Theme.textColor
                        font.pixelSize: 12
                        elide: Text.ElideRight
                    }

                    Label {
                        Layout.preferredWidth: 80
                        text: model.pid || ""
                        color: FishUI.Theme.textColor
                        font.pixelSize: 11
                    }

                    Label {
                        Layout.preferredWidth: 300
                        text: model.description || ""
                        color: FishUI.Theme.disabledTextColor
                        font.pixelSize: 11
                        elide: Text.ElideRight
                    }

                    Label {
                        Layout.preferredWidth: 80
                        text: {
                            var state = model.status || ""
                            if (state === "active" || state === "running") return qsTr("运行中")
                            if (state === "inactive" || state === "dead") return qsTr("已停止")
                            if (state === "failed") return qsTr("失败")
                            return state
                        }
                        color: {
                            var state = model.status || ""
                            if (state === "active" || state === "running") return FishUI.Theme.greenColor
                            if (state === "failed") return FishUI.Theme.redColor
                            return FishUI.Theme.disabledTextColor
                        }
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
                text: qsTr("正在获取服务信息...")
                color: FishUI.Theme.disabledTextColor
                visible: (svcMgr ? svcMgr.serviceCount : 0) === 0
            }

            ScrollBar.vertical: ScrollBar { active: true }
        }
    }
}
