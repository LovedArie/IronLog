import QtQuick

// A small pill: kind new | pr | xp | plain.
Rectangle {
    property string text: ""
    property string kind: "plain"
    implicitWidth: t.implicitWidth + 16; implicitHeight: 22
    width: implicitWidth; height: implicitHeight
    radius: 11
    color: kind === "new" ? Theme.primary : kind === "pr" ? Theme.statusOn : kind === "xp" ? Theme.xp : Theme.surfaceVariant
    Text {
        id: t
        anchors.centerIn: parent
        text: parent.text
        color: parent.kind === "new" ? Theme.inkOnPrimary : parent.kind === "plain" ? Theme.ink : "#FFFFFF"
        font.pixelSize: 12; font.weight: Font.Bold
    }
}
