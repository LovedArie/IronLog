import QtQuick

// A progress bar, value 0..1. kind: primary | xp | ok | below | above | fade (striped = fading).
Rectangle {
    id: root
    property real value: 0
    property string kind: "primary"
    width: parent ? parent.width : 0
    implicitHeight: 10
    height: implicitHeight
    radius: height / 2
    color: Theme.surfaceVariant
    clip: true
    readonly property color _c: kind === "xp" ? Theme.xp : kind === "ok" ? Theme.statusOn
        : kind === "below" ? Theme.statusBelow : kind === "above" ? Theme.statusAbove
        : kind === "fade" ? Theme.fading : Theme.primary
    Rectangle {
        id: fillRect
        height: parent.height; radius: parent.radius
        width: parent.width * Math.max(0, Math.min(1, root.value))
        color: root.kind === "fade" ? "transparent" : root._c
        border.width: root.kind === "fade" ? 1 : 0
        border.color: root._c
        clip: true
        Behavior on width { NumberAnimation { duration: Theme.durValue } }
        Row {   // stripes: texture, so fading never relies on colour alone
            visible: root.kind === "fade"
            x: -10; spacing: 4
            Repeater {
                model: root.kind === "fade" ? Math.max(0, Math.ceil(root.width / 8) + 4) : 0
                Rectangle { width: 4; height: 30; y: -10; rotation: 45; color: root._c }
            }
        }
    }
}
