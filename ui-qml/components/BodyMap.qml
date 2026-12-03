import QtQuick

// The body, front and back (F12). Each skill's area is filled in the ONE
// `xp` hue — darker = higher level — with stripes when it is fading (a
// texture, never colour alone), and a numbered pin on joints with recent pain.
// The outlines come from assets/game/bodymap-paths.json (same body as the
// exercise diagrams); taps are resolved with the colour key in GameVM.
//
//   BodyMap { onPicked: skill => Nav.sheet("SkillSheet", {skill: skill}) }
//   BodyMap { only: "Legs"; interactive: false }        // mini map: one area lit
Item {
    id: root
    property string only: ""                 // "" = the whole sheet; a skill = only that area in xp
    property bool interactive: true
    property bool labels: true               // FRONT / BACK under the figures
    property var map: { App.watch(App.rev); return GameVM.bodyMap() }
    signal picked(string skill)

    // The part of the 1200 × 800 drawing that holds the two figures.
    readonly property real vbX: 140
    readonly property real vbW: 930
    readonly property real vbH: 790
    readonly property real k: width / vbW
    readonly property var order: ["Legs", "Core", "Back", "Arms", "Chest", "Shoulders"]

    width: parent ? parent.width : 0
    implicitHeight: canvas.height + (labels ? 24 : 0)
    height: implicitHeight
    Accessible.role: Accessible.Graphic
    Accessible.name: only !== "" ? only + " highlighted on the body map"
                                 : "Body map. Darker means a higher level; stripes mean fading soon."

    // "M836 282 836 356 …Z M…" → [[x, y, x, y, …], …]. The file only uses M, implied lines and Z.
    function polygons(d) {
        const out = []
        for (const part of d.split("M")) {
            const nums = part.replace("Z", "").trim().split(/[\s,]+/).map(Number).filter(n => !isNaN(n))
            if (nums.length >= 6) out.push(nums)
        }
        return out
    }
    readonly property var shapes: {
        const text = App.readText(":/assets/game/bodymap-paths.json")
        const out = {}
        if (text === "") return out
        const paths = JSON.parse(text).paths
        for (const name in paths) out[name] = polygons(paths[name])
        return out
    }

    Canvas {
        id: canvas
        width: root.width
        height: Math.max(0, Math.round(root.vbH * root.k))
        property color dark: Theme.dark ? "#000000" : "#FFFFFF"   // repaint when the theme flips
        onDarkChanged: requestPaint()
        onWidthChanged: requestPaint()
        Connections { target: root; function onMapChanged() { canvas.requestPaint() } function onOnlyChanged() { canvas.requestPaint() } }

        function trace(ctx, polys) {
            ctx.beginPath()
            for (const p of polys) {
                ctx.moveTo(p[0], p[1])
                for (let i = 2; i + 1 < p.length; i += 2) ctx.lineTo(p[i], p[i + 1])
                ctx.closePath()
            }
        }
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            if (root.k <= 0) return
            ctx.scale(root.k, root.k)
            ctx.translate(-root.vbX, 0)
            const plain = String(Theme.surfaceVariant)
            if (root.shapes.none) { trace(ctx, root.shapes.none); ctx.fillStyle = plain; ctx.fill() }
            for (const name of root.order) {
                const polys = root.shapes[name]
                if (!polys) continue
                const area = root.map.areas[name] || {level: 1, fading: false, shade: 0.2}
                trace(ctx, polys)
                if (root.only !== "") {
                    ctx.fillStyle = name === root.only ? String(Theme.xp) : plain
                    ctx.fill()
                    continue
                }
                ctx.fillStyle = String(Theme.tint(Theme.xp, area.fading ? 0.3 : area.shade))
                ctx.fill()
                if (area.fading) {          // stripes, clipped to the area
                    ctx.save()
                    ctx.clip()
                    ctx.strokeStyle = String(Theme.fading)
                    ctx.lineWidth = 7
                    ctx.beginPath()
                    for (let x = -800; x < 1200; x += 22) { ctx.moveTo(x, 0); ctx.lineTo(x + 800, 800) }
                    ctx.stroke()
                    ctx.restore()
                }
            }
        }

        MouseArea {
            anchors.fill: parent
            enabled: root.interactive
            onClicked: mouse => {
                const skill = GameVM.skillAt(Math.round(mouse.x / root.k + root.vbX), Math.round(mouse.y / root.k))
                if (skill !== "") root.picked(skill)
            }
        }

        // Pain pins: a number (or "!" for a red flag), not just a colour.
        Repeater {
            model: root.only === "" ? root.map.pins : []
            Rectangle {
                id: pin
                required property var modelData
                readonly property real r: Math.max(11, 30 * root.k)
                x: (modelData.x - root.vbX) * root.k - r
                y: modelData.y * root.k - r
                width: 2 * r; height: 2 * r; radius: r
                color: Theme.danger
                border.width: 2; border.color: Theme.surface
                Accessible.role: Accessible.Button
                Accessible.name: modelData.text
                Text {
                    anchors.centerIn: parent
                    text: pin.modelData.flagged ? "!" : pin.modelData.level
                    color: "#FFFFFF"; font.pixelSize: Math.max(12, pin.r); font.bold: true
                }
                MouseArea {
                    anchors.centerIn: parent
                    width: Math.max(Theme.tap, parent.width); height: width
                    enabled: root.interactive
                    onClicked: root.picked(pin.modelData.skill)
                }
            }
        }
    }
    Txt {
        visible: root.labels
        x: (365 - root.vbX) * root.k - width / 2; y: canvas.height + 4
        kind: "over"; text: "Front"
    }
    Txt {
        visible: root.labels
        x: (830 - root.vbX) * root.k - width / 2; y: canvas.height + 4
        kind: "over"; text: "Back"
    }
}
