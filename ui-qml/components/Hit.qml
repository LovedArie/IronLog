import QtQuick

// The click area of a control (UI spec 11, DW-6): a pointing hand, an 8 % ink
// overlay under the mouse and 12 % while pressed. The hover part shows only
// once a mouse has been seen, so a touch screen never leaves it stuck on.
//   Rectangle { radius: 12; Hit { onClicked: … } }
MouseArea {
    id: root
    property real radius: parent && parent.radius !== undefined ? parent.radius : 0
    property bool feedback: true
    anchors.fill: parent
    hoverEnabled: true
    cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
    Rectangle {
        anchors.fill: parent
        radius: root.radius
        color: Theme.ink
        opacity: !root.feedback || !root.enabled ? 0 : root.pressed ? 0.12 : root.containsMouse && Nav.hasMouse ? 0.08 : 0
    }
}