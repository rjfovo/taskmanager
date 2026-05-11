import QtQuick 6.0
import QtQuick.Controls 6.0
import QtQuick.Layouts 6.0
import FishUI 1.0 as FishUI

Item {
    id: root
    property var dbusClient

    property var serviceData: []

    Timer {
        interval: 5000
        running: true
        repeat: true
        onTriggered: {
            if (!dbusClient) return
            try {
                var infoStr = dbusClient.getServices()
                if (infoStr && infoStr !== "[]") {
                    serviceData = JSON.parse(infoStr)
                }
            } catch (e) {
                console.log("Error parsing service data:", e)
            }
        }
    }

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
            model: serviceData.length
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
                        text: serviceData[index] ? serviceData[index].name || "" : ""
                        color: FishUI.Theme.textColor
                        font.pixelSize: 12
                        elide: Text.ElideRight
                    }

                    Label {
                        Layout.preferredWidth: 80
                        text: serviceData[index] ? (serviceData[index].pid || "") : ""
                        color: FishUI.Theme.textColor
                        font.pixelSize: 11
                    }

                    Label {
                        Layout.preferredWidth: 300
                        text: serviceData[index] ? serviceData[index].description || "" : ""
                        color: FishUI.Theme.disabledTextColor
                        font.pixelSize: 11
                        elide: Text.ElideRight
                    }

                    Label {
                        Layout.preferredWidth: 80
                        text: serviceData[index] ? serviceData[index].status || "" : ""
                        color: {
                            if (!serviceData[index]) return FishUI.Theme.disabledTextColor
                            var state = serviceData[index].status || ""
                            if (state === "运行中") return FishUI.Theme.greenColor
                            if (state === "失败") return FishUI.Theme.redColor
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
                visible: serviceData.length === 0
            }

            ScrollBar.vertical: ScrollBar { active: true }
        }
    }
}
