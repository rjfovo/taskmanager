import QtQuick 6.0
import QtQuick.Controls 6.0
import QtQuick.Layouts 6.0
import FishUI 1.0 as FishUI

Rectangle {
    id: root
    property string title: ""
    property string chartTitle: title  // 别名，兼容 PerformancePage
    property color lineColor: FishUI.Theme.blueColor
    property real currentValue: 0
    property string valueUnit: "%"
    property int valueDecimals: 1
    property var historyData: []  // 历史数据数组
    property var chartData: historyData  // 别名，兼容 PerformancePage
    property real maxValue: 100  // 最大值

    color: FishUI.Theme.secondBackgroundColor
    radius: FishUI.Theme.mediumRadius
    border.color: FishUI.Theme.darkMode ? "#333333" : "#E0E0E0"
    border.width: 1

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        // 标题行
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Label {
                text: root.title
                color: FishUI.Theme.textColor
                font.pixelSize: 13
                font.bold: true
            }

            Item { Layout.fillWidth: true }

            Label {
                text: root.currentValue.toFixed(root.valueDecimals) + root.valueUnit
                color: root.lineColor
                font.pixelSize: 18
                font.bold: true
            }
        }

        // 折线图
        Canvas {
            id: canvas
            Layout.fillWidth: true
            Layout.fillHeight: true
            antialiasing: true

            onPaint: {
                var ctx = getContext("2d")
                ctx.reset()

                var w = width
                var h = height
                var data = root.historyData

                if (data.length < 2) {
                    // 画一条平线
                    ctx.strokeStyle = root.lineColor
                    ctx.lineWidth = 2
                    ctx.beginPath()
                    ctx.moveTo(0, h / 2)
                    ctx.lineTo(w, h / 2)
                    ctx.stroke()
                    return
                }

                // 计算最大值
                var maxVal = 100
                for (var i = 0; i < data.length; i++) {
                    if (data[i] > maxVal) maxVal = data[i]
                }
                if (maxVal < 10) maxVal = 100

                // 画网格线
                ctx.strokeStyle = FishUI.Theme.darkMode ? "#333333" : "#E8E8E8"
                ctx.lineWidth = 1
                for (var gi = 0; gi <= 4; gi++) {
                    var gy = h * gi / 4
                    ctx.beginPath()
                    ctx.moveTo(0, gy)
                    ctx.lineTo(w, gy)
                    ctx.stroke()
                }

                // 画折线
                ctx.strokeStyle = root.lineColor
                ctx.lineWidth = 2
                ctx.beginPath()

                var stepX = w / (data.length - 1)
                for (var di = 0; di < data.length; di++) {
                    var x = di * stepX
                    var y = h - (data[di] / maxVal) * h
                    if (y < 0) y = 0
                    if (y > h) y = h

                    if (di === 0) {
                        ctx.moveTo(x, y)
                    } else {
                        ctx.lineTo(x, y)
                    }
                }
                ctx.stroke()

                // 填充渐变区域
                var gradient = ctx.createLinearGradient(0, 0, 0, h)
                var alphaColor = Qt.rgba(root.lineColor.r, root.lineColor.g, root.lineColor.b, 0.3)
                gradient.addColorStop(0, alphaColor)
                gradient.addColorStop(1, "transparent")
                ctx.fillStyle = gradient
                ctx.lineTo(w, h)
                ctx.lineTo(0, h)
                ctx.closePath()
                ctx.fill()
            }

            Connections {
                target: root
                function onHistoryDataChanged() {
                    canvas.requestPaint()
                }
            }

            Component.onCompleted: canvas.requestPaint()
        }
    }
}
