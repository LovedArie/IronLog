import QtQuick

// A big tappable card with a title and a subtitle (wizard and first-run steps).
// With `picture` it shows one pose on the left: `pictureClip` is the part of
// the source file to show, in the file's own pixels (the how-to pictures are
// 1200 × 800 with a pose in each half).
Rectangle {
    id: root
    property string title: ""
    property string subtitle: ""
    property bool selected: false
    property bool suggested: false
    property url picture: ""
    property rect pictureClip: Qt.rect(0, 0, 0, 0)
    readonly property bool hasPicture: String(picture) !== ""
    readonly property real picWidth: hasPicture ? 84 : 0
    signal clicked()
    width: parent ? parent.width : 0
    implicitHeight: Math.max(hasPicture ? 112 : Theme.tapPrimary, col.implicitHeight + 2 * Theme.m)
    radius: Theme.radius
    color: selected ? Theme.tint(Theme.primary, 0.08) : Theme.surface
    border.width: selected || suggested ? 2 : 1
    border.color: selected || suggested ? Theme.primary : Theme.outline
    Accessible.role: Accessible.Button
    Accessible.name: title
    Rectangle {
        visible: root.hasPicture
        x: Theme.s; y: Theme.s
        width: root.picWidth; height: parent.height - 2 * Theme.s
        radius: Theme.radius - 4
        color: "#FDF9F6"            // the pictures' own paper colour
        clip: true
        Image {
            anchors.fill: parent; anchors.margins: 4
            source: root.picture
            sourceClipRect: root.pictureClip.width > 0 ? root.pictureClip : undefined
            fillMode: Image.PreserveAspectFit
            asynchronous: true
            mipmap: true
        }
    }
    Column {
        id: col
        anchors {
            left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter
            leftMargin: root.hasPicture ? root.picWidth + Theme.s + Theme.m : Theme.l
            rightMargin: Theme.l
        }
        Txt { width: parent.width; kind: "title"; text: root.title + (root.selected ? "  ✓" : "") }
        Txt { width: parent.width; kind: "label"; muted: true; text: root.subtitle; visible: text !== "" }
    }
    activeFocusOnTab: true
    Keys.onReturnPressed: root.clicked()
    Keys.onEnterPressed: root.clicked()
    Keys.onSpacePressed: root.clicked()
    FocusRing {}
    Hit { onClicked: root.clicked() }
}
