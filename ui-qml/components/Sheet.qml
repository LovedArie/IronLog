import QtQuick
import QtQuick.Controls.Basic

// A bottom sheet (opened with Nav.sheet). Grab handle, title, ✕ Close,
// scrolling content, optional footer. Tap outside or ✕ to close (G7).
// From 600 dp wide it is a dialog in the middle of the window instead: no
// handle, round corners, the buttons in a row at the bottom right, the first
// one (the primary) on the right (UI spec 11, DW-5).
//
//   Sheet {
//       title: "Edit set"
//       Stepper { … }
//       footer: PrimaryButton { text: "Save"; onClicked: { …; close() } }
//   }
Item {
    id: root
    property string title: ""
    property bool dismissable: true
    default property alias content: col.data
    property alias footer: foot.data
    property alias spacing: col.spacing
    signal closed()
    readonly property bool dialog: !Nav.compact
    anchors.fill: parent
    function close() { Nav.closeSheet(root) }
    // The button Enter presses: the first primary one that shows and is enabled.
    function primaryButton() {
        for (let i = 0; i < foot.children.length; ++i) {
            const b = foot.children[i]
            if (b.visible && b.enabled && b.kind === "primary" && typeof b.clicked === "function") return b
        }
        return null
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.scrim
        opacity: panel.opacity
        MouseArea { anchors.fill: parent; onClicked: if (root.dismissable) root.close() }
    }
    Rectangle {
        id: panel
        readonly property int maxH: root.height * (root.dialog ? 0.8 : 0.86)
        readonly property int chrome: header.height + (foot.children.length > 0 ? foot.implicitHeight + Theme.m : 0) + Theme.l
        width: root.dialog ? Math.min(560, root.width - 48) : Math.min(root.width, 560)
        height: Math.min(maxH, chrome + col.implicitHeight)
        anchors.horizontalCenter: parent.horizontalCenter
        y: (root.dialog ? Math.round((root.height - height) / 2) : root.height - height) + slide
        property real slide: root.dialog ? 16 : 40
        opacity: 0
        radius: 20
        color: Theme.surface
        Rectangle { visible: !root.dialog; anchors.bottom: parent.bottom; width: parent.width; height: 20; color: Theme.surface }   // square bottom corners
        MouseArea { anchors.fill: parent }
        HoverHandler { id: paneHover }
        FocusReveal { pane: sheetFlick }
        Component.onCompleted: { slide = 0; opacity = 1 }
        Behavior on slide { NumberAnimation { duration: Theme.durScreen; easing.type: Easing.OutCubic } }
        Behavior on opacity { NumberAnimation { duration: Theme.durScreen } }

        Item {
            id: header
            width: parent.width; height: root.dialog ? 56 : 60
            Rectangle { visible: !root.dialog; width: 36; height: 4; radius: 2; color: Theme.outline; anchors.horizontalCenter: parent.horizontalCenter; y: 8 }
            Txt {
                anchors { left: parent.left; leftMargin: Theme.l; right: closeBtn.left; bottom: parent.bottom; bottomMargin: 6 }
                kind: "title"; text: root.title; elide: Text.ElideRight; wrapMode: Text.NoWrap
            }
            Btn {
                id: closeBtn
                anchors { right: parent.right; rightMargin: Theme.s; bottom: parent.bottom }
                kind: "text"; width: Theme.tap; fontSize: 26; text: "×"
                Accessible.name: "Close"
                onClicked: root.close()
            }
        }
        Flickable {
            id: sheetFlick
            anchors { top: header.bottom; left: parent.left; right: parent.right; bottom: footArea.top }
            contentHeight: col.implicitHeight
            interactive: contentHeight > height
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: PaneScroll { paneHovered: paneHover.hovered }
            Column { id: col; x: Theme.l; width: parent.width - 2 * Theme.l; spacing: Theme.m }
        }
        Item {
            id: footArea
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom; bottomMargin: Theme.l }
            height: foot.children.length > 0 ? foot.implicitHeight + Theme.m : 0
            // Sheet: full-width buttons, one under the other. Dialog: a row from the right.
            Flow {
                id: foot
                readonly property bool dialogButtons: root.dialog   // Btn sizes itself by this
                x: Theme.l; y: Theme.m; width: parent.width - 2 * Theme.l; spacing: Theme.s
                layoutDirection: root.dialog ? Qt.RightToLeft : Qt.LeftToRight
            }
        }
    }
}
