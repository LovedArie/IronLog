import QtQuick

// A surface with padding. accent: "" | "warn" | "alert" | "info" | "xp" adds a left bar.
Rectangle {
    id: root
    default property alias content: col.data
    property string accent: ""
    property int padding: Theme.l
    property alias spacing: col.spacing
    property bool tappable: false
    signal clicked()
    width: parent ? parent.width : 0
    implicitHeight: col.implicitHeight + 2 * padding
    radius: Theme.radius
    color: Theme.surface
    border.width: Theme.dark ? 0 : 1
    border.color: Theme.surfaceVariant
    Rectangle {
        visible: root.accent !== ""
        width: 4; radius: 2
        anchors { left: parent.left; top: parent.top; bottom: parent.bottom; margins: 1 }
        color: root.accent === "alert" ? Theme.danger : root.accent === "info" ? Theme.primary
             : root.accent === "xp" ? Theme.xp : Theme.fading
    }
    activeFocusOnTab: tappable
    Keys.onReturnPressed: if (tappable) root.clicked()
    Keys.onEnterPressed: if (tappable) root.clicked()
    Keys.onSpacePressed: if (tappable) root.clicked()
    FocusRing {}
    Hit { enabled: root.tappable; onClicked: root.clicked() }
    Column {
        id: col
        x: root.padding; y: root.padding
        width: root.width - 2 * root.padding
        spacing: Theme.s
    }
}
