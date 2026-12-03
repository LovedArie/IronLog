import QtQuick

// One series, one axis (ADR-008: drawn by hand, no chart module).
//   LineChart { values: [40, 42, 45]; labels: ["28 Sep", "16 Nov"]; unit: "kg"; lowerIsBetter: false }
// The best point is ringed and named in words below the chart (never colour alone).
Column {
    id: root
    property var values: []
    property var labels: []             // [first, last] x-axis labels
    property string unit: ""
    property bool lowerIsBetter: false
    property int chartHeight: 150
    property int decimals: 1
    property bool showBest: true        // ring the best point and name it (off for weight, waist)
    width: parent ? parent.width : 0
    spacing: Theme.xs
    readonly property real _min: values.length ? Math.min.apply(null, values) : 0
    readonly property real _max: values.length ? Math.max.apply(null, values) : 1
    function fmt(v) { return Number(v).toFixed(decimals).replace(/\.0+$/, "") + (unit ? " " + unit : "") }
    onValuesChanged: canvas.requestPaint()
    Canvas {
        id: canvas
        width: parent.width; height: root.chartHeight
        property color line: Theme.series
        property color grid: Theme.surfaceVariant
        property color text: Theme.inkMuted
        onLineChanged: requestPaint()
        onWidthChanged: requestPaint()
        onPaint: {
            const ctx = getContext("2d"), v = root.values, n = v.length
            ctx.reset()
            const padL = 8, padR = 8, padT = 12, padB = 12, w = width - padL - padR, h = height - padT - padB
            const span = (root._max - root._min) || 1
            ctx.strokeStyle = grid; ctx.lineWidth = 1
            for (let g = 0; g <= 2; ++g) { const y = padT + h * g / 2; ctx.beginPath(); ctx.moveTo(padL, y); ctx.lineTo(padL + w, y); ctx.stroke() }
            if (n === 0) return
            const X = i => padL + (n === 1 ? w / 2 : w * i / (n - 1))
            const Y = val => padT + h * (1 - (val - root._min) / span)
            ctx.strokeStyle = line; ctx.lineWidth = 2.5; ctx.lineJoin = "round"
            ctx.beginPath()
            for (let i = 0; i < n; ++i) { if (i === 0) ctx.moveTo(X(i), Y(v[i])); else ctx.lineTo(X(i), Y(v[i])) }
            ctx.stroke()
            ctx.fillStyle = line
            for (let i = 0; i < n; ++i) { ctx.beginPath(); ctx.arc(X(i), Y(v[i]), 3, 0, 2 * Math.PI); ctx.fill() }
            if (!root.showBest) return
            const best = root.lowerIsBetter ? root._min : root._max, bi = v.indexOf(best)
            ctx.lineWidth = 2; ctx.beginPath(); ctx.arc(X(bi), Y(best), 7, 0, 2 * Math.PI); ctx.stroke()
        }
    }
    Item {
        width: parent.width; height: 16
        Txt { anchors.left: parent.left; kind: "caption"; muted: true; text: root.labels.length ? root.labels[0] : "" }
        Txt { anchors.right: parent.right; kind: "caption"; muted: true; text: root.labels.length > 1 ? root.labels[root.labels.length - 1] : "" }
    }
    Txt {
        width: parent.width; kind: "caption"; muted: true
        visible: root.values.length > 0
        text: (root.showBest ? "Best " + root.fmt(root.lowerIsBetter ? root._min : root._max) + " · latest " : "Latest ") + root.fmt(root.values.length ? root.values[root.values.length - 1] : 0)
    }
}
