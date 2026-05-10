import QtQuick 6.0
import QtQuick.Controls 6.0
import QtQuick.Layouts 6.0
import FishUI 1.0 as FishUI

Rectangle {
    id: root
    property var diskMonitor

    color: FishUI.Theme.secondBackgroundColor
    radius: FishUI.Theme.mediumRadius
    border.color: FishUI.Theme.darkMode ? "#333333" : "#E0E0E0"
    border.width: 1

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 6

        Label {
            text: qsTr("磁盘")
            color: FishUI.Theme.textColor
            font.pixelSize: 16
            font.bold: true
        }

        Item { height: 4 }

        // 磁盘列表 - 使用 Q_INVOKABLE 方法
        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: diskMonitor ? diskMonitor.diskCount : 0
            delegate: Item {
                height: 60
                width: parent.width

                ColumnLayout {
                    anchors.fill: parent
                    anchors.rightMargin: 8
                    spacing: 4

                    Label {
                        text: diskMonitor ? diskMonitor.diskName(index) : ""
                        color: FishUI.Theme.textColor
                        font.pixelSize: 12
                        font.bold: true
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 16

                        ColumnLayout {
                            spacing: 2
                            Label {
                                text: qsTr("读取:")
                                color: FishUI.Theme.disabledTextColor
                                font.pixelSize: 10
                            }
                            Label {
                                text: {
                                    if (!diskMonitor) return "0 B/s"
                                    var val = diskMonitor.diskReadSpeed(index) || 0
                                    if (val < 1024) return val.toFixed(1) + " B/s"
                                    if (val < 1048576) return (val / 1024).toFixed(1) + " KB/s"
                                    return (val / 1048576).toFixed(1) + " MB/s"
                                }
                                color: FishUI.Theme.blueColor
                                font.pixelSize: 12
                                font.bold: true
                            }
                        }

                        ColumnLayout {
                            spacing: 2
                            Label {
                                text: qsTr("写入:")
                                color: FishUI.Theme.disabledTextColor
                                font.pixelSize: 10
                            }
                            Label {
                                text: {
                                    if (!diskMonitor) return "0 B/s"
                                    var val = diskMonitor.diskWriteSpeed(index) || 0
                                    if (val < 1024) return val.toFixed(1) + " B/s"
                                    if (val < 1048576) return (val / 1024).toFixed(1) + " KB/s"
                                    return (val / 1048576).toFixed(1) + " MB/s"
                                }
                                color: FishUI.Theme.orangeColor
                                font.pixelSize: 12
                                font.bold: true
                            }
                        }

                        Item { Layout.fillWidth: true }
                    }
                }
            }

            Label {
                anchors.centerIn: parent
                text: qsTr("无磁盘信息")
                color: FishUI.Theme.disabledTextColor
                visible: (diskMonitor ? diskMonitor.diskCount : 0) === 0
            }
        }
    }
}
