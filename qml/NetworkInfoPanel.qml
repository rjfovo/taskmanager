import QtQuick 6.0
import QtQuick.Controls 6.0
import QtQuick.Layouts 6.0
import FishUI 1.0 as FishUI

Rectangle {
    id: root
    property var dbusClient

    color: FishUI.Theme.secondBackgroundColor
    radius: FishUI.Theme.mediumRadius
    border.color: FishUI.Theme.darkMode ? "#333333" : "#E0E0E0"
    border.width: 1

    property var netInfoData: []

    Timer {
        interval: 2000
        running: true
        repeat: true
        onTriggered: {
            if (!dbusClient) return
            try {
                var infoStr = dbusClient.getNetworkInfo()
                if (infoStr && infoStr !== "[]") {
                    netInfoData = JSON.parse(infoStr)
                }
            } catch (e) {
                console.log("Error parsing network info:", e)
            }
        }
    }

    function formatSpeed(bytesPerSec) {
        if (!bytesPerSec) return "0.0 Mbps"
        // 转换为 Mbps (1 MB/s = 8 Mbps)
        var gbps = (bytesPerSec / 1073741824) * 8
        if (gbps >= 1.0) return gbps.toFixed(1) + " Gbps"
        var mbps = (bytesPerSec / 1048576) * 8
        if (mbps < 0.1) return "0.0 Mbps"
        return mbps.toFixed(1) + " Mbps"
    }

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

        // 总速度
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
                    text: formatSpeed(dbusClient ? dbusClient.totalNetworkDownloadSpeed : 0)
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
                    text: formatSpeed(dbusClient ? dbusClient.totalNetworkUploadSpeed : 0)
                    color: FishUI.Theme.orangeColor
                    font.pixelSize: 14
                    font.bold: true
                }
            }

            Item { Layout.fillWidth: true }
        }

        Item { height: 8 }

        // 网络接口列表
        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: netInfoData.length
            delegate: Item {
                height: 50
                width: parent.width

                ColumnLayout {
                    anchors.fill: parent
                    anchors.rightMargin: 8
                    spacing: 4

                    Label {
                        text: netInfoData[index] ? netInfoData[index].name || "" : ""
                        color: FishUI.Theme.textColor
                        font.pixelSize: 12
                        font.bold: true
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 16

                        Label {
                            text: qsTr("下载:") + " " + (netInfoData[index] ? formatSpeed(netInfoData[index].downloadSpeed || 0) : "0 B/s")
                            color: FishUI.Theme.blueColor
                            font.pixelSize: 11
                        }

                        Label {
                            text: qsTr("上传:") + " " + (netInfoData[index] ? formatSpeed(netInfoData[index].uploadSpeed || 0) : "0 B/s")
                            color: FishUI.Theme.orangeColor
                            font.pixelSize: 11
                        }

                        Item { Layout.fillWidth: true }
                    }
                }
            }

            Label {
                anchors.centerIn: parent
                text: qsTr("无网络接口信息")
                color: FishUI.Theme.disabledTextColor
                visible: netInfoData.length === 0
            }
        }
    }
}
