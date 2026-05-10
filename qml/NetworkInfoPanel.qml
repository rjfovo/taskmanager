import QtQuick 6.0
import QtQuick.Controls 6.0
import QtQuick.Layouts 6.0
import FishUI 1.0 as FishUI

Rectangle {
    id: root
    property var networkMonitor

    color: FishUI.Theme.secondBackgroundColor
    radius: FishUI.Theme.mediumRadius
    border.color: FishUI.Theme.darkMode ? "#333333" : "#E0E0E0"
    border.width: 1

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 6

        Label {
            text: qsTr("网络")
            color: FishUI.Theme.textColor
            font.pixelSize: 16
            font.bold: true
        }

        Item { height: 4 }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 12

            RowLayout {
                Layout.fillWidth: true
                spacing: 16

                ColumnLayout {
                    spacing: 2
                    Label {
                        text: qsTr("下载速度:")
                        color: FishUI.Theme.disabledTextColor
                        font.pixelSize: 11
                    }
                    Label {
                        text: {
                            if (!networkMonitor) return "0 B/s"
                            var val = networkMonitor.downloadSpeed || 0
                            if (val < 1024) return val.toFixed(1) + " B/s"
                            if (val < 1048576) return (val / 1024).toFixed(1) + " KB/s"
                            return (val / 1048576).toFixed(1) + " MB/s"
                        }
                        color: FishUI.Theme.blueColor
                        font.pixelSize: 14
                        font.bold: true
                    }
                }

                ColumnLayout {
                    spacing: 2
                    Label {
                        text: qsTr("上传速度:")
                        color: FishUI.Theme.disabledTextColor
                        font.pixelSize: 11
                    }
                    Label {
                        text: {
                            if (!networkMonitor) return "0 B/s"
                            var val = networkMonitor.uploadSpeed || 0
                            if (val < 1024) return val.toFixed(1) + " B/s"
                            if (val < 1048576) return (val / 1024).toFixed(1) + " KB/s"
                            return (val / 1048576).toFixed(1) + " MB/s"
                        }
                        color: FishUI.Theme.orangeColor
                        font.pixelSize: 14
                        font.bold: true
                    }
                }

                Item { Layout.fillWidth: true }
            }

            Item { Layout.fillHeight: true }
        }
    }
}
