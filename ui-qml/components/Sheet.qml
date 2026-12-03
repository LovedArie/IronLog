import QtQuick

// A bottom sheet (opened with Nav.sheet). Grab handle, title, ✕ Close,
// scrolling content, optional footer. Tap outside or ✕ to close (G7).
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
    anchors.fill: parent
    function close() { Nav.closeSheet(root) }

    Rectangle {
        anchors.fill: parent
        color: Theme.scrim
        opacity: panel.opacity
        MouseArea { anchors.fill: parent; onClicked: if (root.dismissable) root.close() }
    }
    Rectangle {
        id: panel
        readonly property int maxH: root.height * 0.86
        readonly property int chrome: header.height + (foot.children.length > 0 ? foot.implicitHeight + Theme.m : 0) + Theme.l
        width: Math.min(root.width, 560)
        height: Math.min(maxH, chrome + col.implicitHeight)
        anchors.horizontalCenter: parent.horizontalCenter
        y: root.height - height + slide
        property real slide: 40
        opacity: 0
        radius: 20
        color: Theme.surface
        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 20; color: Theme.surface }   // square bottom corners
        MouseArea { anchors.fill: parent }
        Component.onCompleted: { slide = 0; opacity = 1 }
        Behavior on slide { NumberAnimation { duration: Theme.durScreen; easing.type: Easing.OutCubic } }
        Behavior on opacity { NumberAnimation { duration: Theme.durScreen } }

        Item {
            id: header
            width: parent.width; height: 60
            Rectangle { width: 36; height: 4; radius: 2; color: Theme.outline; anchors.horizontalCenter: parent.horizontalCenter; y: 8 }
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
            anchors { top: header.bottom; left: parent.left; right: parent.right; bottom: footArea.top }
            contentHeight: col.implicitHeight
            interactive: contentHeight > height
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            Column { id: col; x: Theme.l; width: parent.width - 2 * Theme.l; spacing: Theme.m }
        }
        Item {
            id: footArea
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom; bottomMargin: Theme.l }
            height: foot.children.length > 0 ? foot.implicitHeight + Theme.m : 0
            Column { id: foot; x: Theme.l; y: Theme.m; width: parent.width - 2 * Theme.l; spacing: Theme.s }
        }
    }
}
