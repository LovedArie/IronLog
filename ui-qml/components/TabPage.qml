import QtQuick

// One of the four tabs: a title, optional top-right actions, scrolling content.
Rectangle {
    id: root
    property string title: ""
    property string subtitle: ""
    default property alias content: col.data
    property alias actions: actionRow.data
    property alias footer: foot.data
    property alias spacing: col.spacing
    color: Theme.background
    Item {
        id: top
        width: parent.width; height: 64
        Column {
            anchors { left: parent.left; leftMargin: Theme.l; right: actionRow.left; rightMargin: Theme.s; verticalCenter: parent.verticalCenter }
            Txt { width: parent.width; kind: "headline"; text: root.title }
            Txt { width: parent.width; kind: "label"; muted: true; text: root.subtitle; visible: text !== "" }
        }
        Row {
            id: actionRow
            anchors { right: parent.right; rightMargin: Theme.l; verticalCenter: parent.verticalCenter }
            spacing: Theme.s
        }
    }
    Flickable {
        id: flick
        anchors { top: top.bottom; left: parent.left; right: parent.right; bottom: bottomArea.top }
        contentHeight: col.implicitHeight + Theme.xl
        interactive: contentHeight > height
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        Column {
            id: col
            x: Theme.l
            width: Math.min(flick.width - 2 * Theme.l, 720)
            spacing: Theme.m
        }
    }
    Rectangle {
        id: bottomArea
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: foot.children.length > 0 ? foot.implicitHeight + 2 * Theme.m : 0
        visible: height > 0
        color: Theme.background
        Column { id: foot; x: Theme.l; y: Theme.m; width: Math.min(parent.width - 2 * Theme.l, 720); spacing: Theme.s }
    }
}
