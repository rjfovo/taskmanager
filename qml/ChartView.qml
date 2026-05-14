import QtQuick 6.0
import QtQuick.Controls 6.0
import QtQuick.Layouts 6.0
import FishUI 1.0 as FishUI

Rectangle {
    id: root
    property string title: ""
    property color lineColor: FishUI.Theme.blueColor
    property real currentValue: 0
    property string valueUnit: "%"
    property int valueDecimals: 1
    property var chartData: []  // 历史数据数组
    property real maxValue: 100  // 最大值
    property bool showGrid: true  // 显示网格
    property bool miniMode: false  // 迷你模式（侧边栏用）

    color: FishUI.Theme.secondBackgroundColor
    radius: miniMode ? 4 : FishUI.Theme.mediumRadius
    border.color: FishUI.Theme.darkMode ? "#333333" : "#E0E0E0"
    border.width: 1

    // 暴露重绘方法给外部调用
    function refresh() {
        canvas.requestPaint()
    }

    // 监听 chartData 变化自动重绘
    onChartDataChanged: {
        canvas.requestPaint()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: miniMode ? 4 : 12
        spacing: miniMode ? 2 : 8

        // 标题行（迷你模式不显示标题）
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            visible: !miniMode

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
                var data = root.chartData

                // 计算最大值
                var maxVal = root.maxValue
                if (maxVal <= 0) maxVal = 100
                for (var i = 0; i < data.length; i++) {
                    if (data[i] > maxVal) maxVal = data[i]
                }
                if (maxVal > root.maxValue) {
                    maxVal = Math.ceil(maxVal / 10) * 10
                }

                var gridCols = miniMode ? 8 : 15
                var gridRows = miniMode ? 4 : 10
                var padding = 0
                var plotW = w - padding * 2
                var plotH = h - padding * 2

                // 画网格
                if (root.showGrid) {
                    ctx.strokeStyle = FishUI.Theme.darkMode ? "#2a2a3e" : "#E8E8E8"
                    ctx.lineWidth = 1

                    for (var ri = 0; ri <= gridRows; ri++) {
                        var gy = padding + plotH * ri / gridRows
                        ctx.beginPath()
                        ctx.moveTo(padding, gy)
                        ctx.lineTo(w - padding, gy)
                        ctx.stroke()
                    }

                    for (var ci = 0; ci <= gridCols; ci++) {
                        var gx = padding + plotW * ci / gridCols
                        ctx.beginPath()
                        ctx.moveTo(gx, padding)
                        ctx.lineTo(gx, h - padding)
                        ctx.stroke()
                    }

                    // Y 轴刻度（非迷你模式）
                    if (!miniMode) {
                        ctx.fillStyle = FishUI.Theme.disabledTextColor
                        ctx.font = "9px sans-serif"
                        ctx.textAlign = "right"
                        ctx.textBaseline = "middle"
                        for (var ri2 = 0; ri2 <= gridRows; ri2++) {
                            var labelY = padding + plotH * ri2 / gridRows
                            var labelVal = maxVal - (maxVal * ri2 / gridRows)
                            ctx.fillText(labelVal.toFixed(0), w - padding - 4, labelY)
                        }
                    }
                }

                if (data.length < 2) {
                    // 数据不足时画一条基线在底部
                    ctx.strokeStyle = root.lineColor
                    ctx.lineWidth = miniMode ? 1.5 : 2
                    ctx.globalAlpha = 0.3
                    ctx.beginPath()
                    ctx.moveTo(padding, padding + plotH)
                    ctx.lineTo(w - padding, padding + plotH)
                    ctx.stroke()
                    ctx.globalAlpha = 1.0
                    return
                }

                // 画折线
                ctx.strokeStyle = root.lineColor
                ctx.lineWidth = miniMode ? 1.5 : 2
                ctx.beginPath()

                var maxPoints = Math.min(data.length, 60)
                var startIdx = data.length - maxPoints

                for (var di = 0; di < maxPoints; di++) {
                    var idx = startIdx + di
                    var x = padding + plotW * (di + 1) / maxPoints
                    var y = padding + plotH - (data[idx] / maxVal) * plotH
                    if (y < padding) y = padding
                    if (y > padding + plotH) y = padding + plotH

                    if (di === 0) {
                        ctx.moveTo(x, y)
                    } else {
                        ctx.lineTo(x, y)
                    }
                }
                ctx.stroke()

                // 填充渐变
                if (!miniMode) {
                    var gradient = ctx.createLinearGradient(0, padding, 0, padding + plotH)
                    var alphaColor = Qt.rgba(root.lineColor.r, root.lineColor.g, root.lineColor.b, 0.2)
                    gradient.addColorStop(0, alphaColor)
                    gradient.addColorStop(1, "transparent")
                    ctx.fillStyle = gradient
                    ctx.lineTo(w - padding, padding + plotH)
                    ctx.lineTo(padding, padding + plotH)
                    ctx.closePath()
                    ctx.fill()
                }
            }

            Component.onCompleted: canvas.requestPaint()
        }
    }
}
