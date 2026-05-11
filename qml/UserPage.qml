import QtQuick 6.0
import QtQuick.Controls 6.0
import QtQuick.Layouts 6.0
import FishUI 1.0 as FishUI

Item {
    id: root
    property var dbusClient

    property var userData: []

    Timer {
        interval: 2000
        running: true
        repeat: true
        onTriggered: {
            if (!dbusClient) return
            try {
                var infoStr = dbusClient.getUsers()
                if (infoStr && infoStr !== "[]") {
                    userData = JSON.parse(infoStr)
                }
            } catch (e) {
                console.log("Error parsing user data:", e)
            }
        }
    }

    function formatSpeed(bytesPerSec) {
        if (!bytesPerSec) return "0 B/s"
        if (bytesPerSec < 1024) return bytesPerSec.toFixed(1) + " B/s"
        if (bytesPerSec < 1048576) return (bytesPerSec / 1024).toFixed(1) + " KB/s"
        return (bytesPerSec / 1048576).toFixed(1) + " MB/s"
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

                Label { text: qsTr("用户"); Layout.preferredWidth: 150; color: FishUI.Theme.disabledTextColor; font.pixelSize: 12 }
                Label { text: qsTr("进程数"); Layout.preferredWidth: 80; color: FishUI.Theme.disabledTextColor; font.pixelSize: 12 }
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
            model: userData.length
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
                        text: userData[index] ? userData[index].name || "" : ""
                        color: FishUI.Theme.textColor
                        font.pixelSize: 12
                        font.bold: true
                    }

                    Label {
                        Layout.preferredWidth: 80
                        text: userData[index] ? (userData[index].processCount || 0) : 0
                        color: FishUI.Theme.textColor
                        font.pixelSize: 11
                    }

                    Label {
                        Layout.preferredWidth: 90
                        text: (userData[index] ? userData[index].cpuUsage || 0 : 0).toFixed(1) + "%"
                        color: FishUI.Theme.textColor
                        font.pixelSize: 11
                    }

                    Label {
                        Layout.preferredWidth: 90
                        text: (userData[index] ? userData[index].memoryUsage || 0 : 0).toFixed(1) + "%"
                        color: FishUI.Theme.textColor
                        font.pixelSize: 11
                    }

                    Label {
                        Layout.preferredWidth: 90
                        text: formatSpeed(userData[index] ? userData[index].diskUsage || 0 : 0)
                        color: FishUI.Theme.textColor
                        font.pixelSize: 11
                    }

                    Label {
                        Layout.preferredWidth: 90
                        text: formatSpeed(userData[index] ? userData[index].networkUsage || 0 : 0)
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
                visible: userData.length === 0
            }

            ScrollBar.vertical: ScrollBar { active: true }
        }
    }
}
