import QtQuick

// One row of a list or settings card: title, optional subtitle, a value or
// any trailing item on the right, optional chevron.
Item {
    id: root
    property string title: ""
    property string subtitle: ""
    property string value: ""
    property bool chevron: false
    property bool divider: true
    property bool tappable: chevron          // false: a row that only shows a value or holds a switch
    property bool selected: false            // the row whose detail the side pane shows
    property alias trailing: trail.data
    signal clicked()
    width: parent ? parent.width : 0
    implicitHeight: Math.max(Theme.tap, texts.implicitHeight + 2 * Theme.s)
    Accessible.role: Accessible.ListItem
    Accessible.name: title
    Accessible.selected: selected
    Rectangle {
        visible: root.selected
        anchors { fill: parent; leftMargin: -Theme.s; rightMargin: -Theme.s }
        radius: Theme.s; color: Theme.tint(Theme.primary, 0.14)
    }
    Rectangle { visible: root.divider && !root.selected; width: parent.width; height: 1; color: Theme.surfaceVariant }
    activeFocusOnTab: tappable
    Keys.onReturnPressed: root.clicked()
    Keys.onEnterPressed: root.clicked()
    Keys.onSpacePressed: root.clicked()
    // ↑ ↓ move along the rows of one list.
    function _step(forward) {
        const n = nextItemInFocusChain(forward)
        if (n && n !== root && n.parent === root.parent) n.forceActiveFocus(forward ? Qt.TabFocusReason : Qt.BacktabFocusReason)
    }
    Keys.onUpPressed: _step(false)
    Keys.onDownPressed: _step(true)
    FocusRing { anchors.leftMargin: -Theme.s; anchors.rightMargin: -Theme.s; anchors.topMargin: 0; anchors.bottomMargin: 0; radius: Theme.s }
    Hit {
        anchors.leftMargin: -Theme.s; anchors.rightMargin: -Theme.s
        radius: Theme.s
        feedback: root.tappable
        cursorShape: root.tappable ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: root.clicked()
    }
    Column {
        id: texts
        anchors { left: parent.left; right: right.left; rightMargin: Theme.s; verticalCenter: parent.verticalCenter }
        Txt { width: parent.width; text: root.title }
        Txt { width: parent.width; kind: "caption"; muted: true; text: root.subtitle; visible: text !== "" }
    }
    Row {
        id: right
        anchors { right: parent.right; verticalCenter: parent.verticalCenter }
        spacing: Theme.s
        Txt { anchors.verticalCenter: parent.verticalCenter; kind: "label"; muted: true; text: root.value; visible: text !== "" }
        Row { id: trail; anchors.verticalCenter: parent.verticalCenter; spacing: Theme.s }
        Text { anchors.verticalCenter: parent.verticalCenter; visible: root.chevron; text: "›"; font.pixelSize: 22; color: Theme.inkMuted }
    }
}
