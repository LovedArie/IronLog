import QtQuick

// Says why a list is empty and offers one action.
Column {
    property string text: ""
    property string actionText: ""
    signal action()
    width: parent ? parent.width : 0
    spacing: Theme.m
    topPadding: Theme.xl; bottomPadding: Theme.xl
    Txt { width: parent.width; muted: true; horizontalAlignment: Text.AlignHCenter; text: parent.text }
    Btn { anchors.horizontalCenter: parent.horizontalCenter; kind: "tonal"; text: parent.actionText; visible: text !== ""; onClicked: parent.action() }
}
