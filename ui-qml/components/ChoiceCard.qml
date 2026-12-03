import QtQuick

// A big tappable card with a title and a subtitle (wizard and first-run steps).
Rectangle {
    id: root
    property string title: ""
    property string subtitle: ""
    property bool selected: false
    property bool suggested: false
    signal clicked()
    width: parent ? parent.width : 0
    implicitHeight: Math.max(Theme.tapPrimary, col.implicitHeight + 2 * Theme.m)
    radius: Theme.radius
    color: selected ? Theme.tint(Theme.primary, 0.08) : Theme.surface
    border.width: selected || suggested ? 2 : 1
    border.color: selected || suggested ? Theme.primary : Theme.outline
    Accessible.role: Accessible.Button
    Accessible.name: title
    Column {
        id: col
        anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter; margins: Theme.l }
        Txt { width: parent.width; kind: "title"; text: root.title + (root.selected ? "  ✓" : "") }
        Txt { width: parent.width; kind: "label"; muted: true; text: root.subtitle; visible: text !== "" }
    }
    MouseArea { anchors.fill: parent; onClicked: root.clicked() }
}
