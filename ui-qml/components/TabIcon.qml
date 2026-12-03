import QtQuick

// The four tab icons, drawn as simple strokes: today | log | progress | you.
Canvas {
    id: root
    property string name: "today"
    property color color: Theme.inkMuted
    width: 24; height: 24
    onColorChanged: requestPaint()
    onPaint: {
        const c = getContext("2d")
        c.reset(); c.strokeStyle = color; c.fillStyle = color; c.lineWidth = 2; c.lineJoin = "round"; c.lineCap = "round"
        c.beginPath()
        if (name === "today") {            // house
            c.moveTo(4, 11); c.lineTo(12, 4); c.lineTo(20, 11); c.moveTo(6, 10); c.lineTo(6, 20); c.lineTo(18, 20); c.lineTo(18, 10)
        } else if (name === "log") {       // list
            for (let y = 6; y <= 18; y += 6) { c.moveTo(4, y); c.lineTo(5, y); c.moveTo(9, y); c.lineTo(20, y) }
        } else if (name === "progress") {  // rising line
            c.moveTo(4, 20); c.lineTo(20, 20); c.moveTo(4, 16); c.lineTo(9, 11); c.lineTo(13, 14); c.lineTo(20, 5)
        } else {                           // person
            c.arc(12, 8, 4, 0, 2 * Math.PI); c.moveTo(4, 21); c.bezierCurveTo(4, 12, 20, 12, 20, 21)
        }
        c.stroke()
    }
}
