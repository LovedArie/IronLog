import QtQuick

// A button. kind: outlined | text | tonal | danger | primary | secondary
Rectangle {
    id: root
    property string text: ""
    property string kind: "outlined"
    property bool fill: false                 // take the parent's width
    property int minHeight: kind === "primary" ? Theme.tapPrimary : Theme.tap
    property int fontSize: kind === "primary" ? 17 : 14
    signal clicked()
    readonly property bool _primary: kind === "primary"
    width: fill && parent ? parent.width : implicitWidth
    implicitWidth: Math.max(Theme.tap, label.implicitWidth + 2 * (kind === "text" ? Theme.s : Theme.l))
    implicitHeight: minHeight
    height: implicitHeight
    radius: height / 2
    color: _primary ? Theme.primary : kind === "tonal" ? Theme.surfaceVariant
         : kind === "secondary" ? Theme.surface : "transparent"
    border.width: kind === "outlined" || kind === "danger" || kind === "secondary" ? 1 : 0
    border.color: kind === "danger" ? Theme.danger : Theme.outline
    opacity: enabled ? 1 : 0.4
    scale: area.pressed ? 0.97 : 1
    Behavior on scale { NumberAnimation { duration: Theme.durPress } }
    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: text
    Accessible.onPressAction: root.clicked()
    Keys.onReturnPressed: root.clicked()
    Keys.onSpacePressed: root.clicked()
    Rectangle {   // focus ring
        anchors.fill: parent; anchors.margins: -3; radius: height / 2
        color: "transparent"; border.width: 3; border.color: Theme.primary
        visible: root.activeFocus && root.focusReason === Qt.TabFocusReason
    }
    Text {
        id: label
        anchors.centerIn: parent
        width: Math.min(implicitWidth, root.width - Theme.s)
        elide: Text.ElideRight
        horizontalAlignment: Text.AlignHCenter
        text: root.text
        color: root._primary ? Theme.inkOnPrimary : root.kind === "text" ? Theme.primary
             : root.kind === "danger" ? Theme.danger : Theme.ink
        font.pixelSize: root.fontSize
        font.weight: root._primary ? Font.Bold : Font.DemiBold
    }
    MouseArea { id: area; anchors.fill: parent; onClicked: root.clicked() }
}
