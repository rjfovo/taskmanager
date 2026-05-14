import QtQuick 6.0
import QtQuick.Controls 6.0
import QtQuick.Layouts 6.0
import QtQuick.Window 6.0
import FishUI 1.0 as FishUI
import taskmanager 1.0

FishUI.Window {
    id: window
    width: 1100
    height: 720
    minimumWidth: 900
    minimumHeight: 600
    title: qsTr("任务管理器")

    // 标题栏内容
    headerItem: Item {
        anchors.fill: parent

        Label {
            anchors.left: parent.left
            anchors.leftMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("任务管理器")
            font.pixelSize: 14
            font.bold: true
            color: FishUI.Theme.textColor
            verticalAlignment: Text.AlignVCenter
        }
    }

    // 当前选中的标签页索引
    property int currentTabIndex: 0

    // 主内容 - 侧边栏布局
    RowLayout {
        anchors.fill: parent
        spacing: 0

        // ========== 左侧主侧边栏 ==========
        Rectangle {
            Layout.preferredWidth: 160
            Layout.fillHeight: true
            color: FishUI.Theme.darkMode ? "#1a1a2e" : "#F0F2F5"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 8
                spacing: 4

                // 主标签按钮
                Repeater {
                    model: [
                        { text: qsTr("进程"), icon: "utilities-system-monitor" },
                        { text: qsTr("性能"), icon: "utilities-system-monitor" },
                        { text: qsTr("用户"), icon: "system-users" },
                        { text: qsTr("服务"), icon: "system-services" }
                    ]

                    delegate: Rectangle {
                        id: tabBtn
                        property bool isSelected: window.currentTabIndex === index
                        Layout.fillWidth: true
                        Layout.preferredHeight: 36
                        radius: 6
                        color: isSelected ? (FishUI.Theme.darkMode ? "#3d3d5c" : "#FFFFFF") : "transparent"

                        Behavior on color {
                            ColorAnimation { duration: 150 }
                        }

                        Label {
                            anchors.left: parent.left
                            anchors.leftMargin: 12
                            anchors.verticalCenter: parent.verticalCenter
                            text: modelData.text
                            color: isSelected ? FishUI.Theme.textColor : FishUI.Theme.disabledTextColor
                            font.pixelSize: 13
                            font.bold: isSelected

                            Behavior on color {
                                ColorAnimation { duration: 150 }
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            hoverEnabled: true
                            onEntered: {
                                if (!isSelected)
                                    tabBtn.color = FishUI.Theme.darkMode ? "#2a2a4a" : "#E8EAF0"
                            }
                            onExited: {
                                if (!isSelected)
                                    tabBtn.color = "transparent"
                            }
                            onClicked: {
                                window.currentTabIndex = index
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

        // ========== 右侧主内容 ==========
        StackLayout {
            id: stackLayout
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: window.currentTabIndex

            ProcessPage {
                id: processPage
                mgr: processManager
            }

            PerformancePage {
                id: performancePage
                dbusClient: processManager
            }

            UserPage {
                id: userPage
                dbusClient: processManager
            }

            ServicePage {
                id: servicePage
                dbusClient: processManager
            }
        }
    }
}
