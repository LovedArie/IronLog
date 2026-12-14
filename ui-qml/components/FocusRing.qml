import QtQuick

// The 2 dp ring around the control that has the keyboard focus. It shows only
// when the focus came by Tab, never after a click or a tap (UI spec 11, DW-6).
Rectangle {
    property Item target: parent
    anchors.fill: parent; anchors.margins: -3
    radius: (target && target.radius !== undefined ? target.radius : 0) + 3
    color: "transparent"
    border.width: 2; border.color: Theme.primary
    visible: target !== null && target.activeFocus && Nav.keyboardNav
}