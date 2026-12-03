import QtQuick

// A one-line trend with no axes.  Sparkline { values: [1, 2, 3] }
Canvas {
    id: root
    property var values: []
    property color line: Theme.series
    implicitWidth: 96; implicitHeight: 28
    width: implicitWidth; height: implicitHeight
    onValuesChanged: requestPaint()
    onLineChanged: requestPaint()
    onPaint: {
        const ctx = getContext("2d"), v = values, n = v.length
        ctx.reset()
        if (n < 2) return
        const mn = Math.min.apply(null, v), mx = Math.max.apply(null, v), sp = (mx - mn) || 1
        ctx.strokeStyle = line; ctx.lineWidth = 2; ctx.lineJoin = "round"
        ctx.beginPath()
        for (let i = 0; i < n; ++i) {
            const x = 2 + (width - 4) * i / (n - 1), y = 3 + (height - 6) * (1 - (v[i] - mn) / sp)
            if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y)
        }
        ctx.stroke()
    }
}
