import QtQuick
import QtQuick.Controls.Basic

// The scrollbar of a pane (UI spec 11, DW-6): 8 dp, shows while the pane
// scrolls or the mouse is over it, can be dragged. Never on a touch-only device.
//   Flickable { ScrollBar.vertical: PaneScroll { paneHovered: hover.hovered } }
ScrollBar {
    id: bar
    property bool paneHovered: false
    policy: ScrollBar.AsNeeded
    visible: Nav.hasMouse && size < 1
    width: 8; padding: 0
    minimumSize: 0.08
    background: null
    contentItem: Rectangle {
        implicitWidth: 8; radius: 4
        color: Theme.ink
        opacity: bar.pressed ? 0.5 : bar.hovered ? 0.4 : bar.active || bar.paneHovered ? 0.22 : 0
        Behavior on opacity { NumberAnimation { duration: Theme.durPress } }
    }
}