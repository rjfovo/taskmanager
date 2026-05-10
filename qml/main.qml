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

    // 主内容
    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // 标签栏 - 使用标准 TabBar
        TabBar {
            id: tabBar
            Layout.fillWidth: true
            Layout.preferredHeight: 40

            background: Rectangle {
                color: FishUI.Theme.secondBackgroundColor
            }

            TabButton {
                text: qsTr("进程")
                width: 100
                font.pixelSize: 13
            }
            TabButton {
                text: qsTr("性能")
                width: 100
                font.pixelSize: 13
            }
            TabButton {
                text: qsTr("用户")
                width: 100
                font.pixelSize: 13
            }
            TabButton {
                text: qsTr("服务")
                width: 100
                font.pixelSize: 13
            }
        }

        // 页面切换
        StackLayout {
            id: stackLayout
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: tabBar.currentIndex

            ProcessPage {
                id: processPage
                mgr: processManager
            }

            PerformancePage {
                id: performancePage
                perfMon: performanceMonitor
                sysInfo: systemInfo
                diskMon: diskMonitor
                netMon: networkMonitor
                gpuMon: gpuMonitor
            }

            UserPage {
                id: userPage
                userMgr: userManager
            }

            ServicePage {
                id: servicePage
                svcMgr: serviceManager
            }
        }
    }
}
