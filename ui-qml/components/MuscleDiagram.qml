import QtQuick

// Front + back muscle diagram: dark blue = main, light blue = helpers.
// The names are always written out too; a missing diagram shows only the text.
Column {
    id: root
    property string exerciseId: ""
    property bool showLegend: true
    readonly property var _ex: App.exercise(exerciseId)
    readonly property url _src: App.muscleUrl(exerciseId)
    width: parent ? parent.width : 0
    spacing: Theme.s
    Rectangle {
        width: parent.width; height: width * 2 / 3; radius: 10
        color: String(root._src) !== "" ? "#FFFFFF" : Theme.surfaceVariant
        clip: true
        Image { anchors.fill: parent; visible: String(root._src) !== ""; source: root._src; fillMode: Image.PreserveAspectFit; asynchronous: true; sourceSize.width: 900 }
        Txt {
            visible: String(root._src) === ""
            anchors.centerIn: parent; width: parent.width - 2 * Theme.l
            horizontalAlignment: Text.AlignHCenter; kind: "label"; muted: true
            text: "No muscle diagram yet. The muscles are listed below."
        }
    }
    Column {
        visible: root.showLegend
        width: parent.width; spacing: 2
        Row {
            spacing: 6; visible: root._ex.main.length > 0
            Rectangle { width: 10; height: 10; radius: 5; color: Theme.muscleMain; anchors.verticalCenter: parent.verticalCenter }
            Txt { kind: "label"; muted: true; text: "Main: " + root._ex.main.join(", ") }
        }
        Row {
            spacing: 6; visible: root._ex.helpers.length > 0
            Rectangle { width: 10; height: 10; radius: 5; color: Theme.muscleHelper; anchors.verticalCenter: parent.verticalCenter }
            Txt { kind: "label"; muted: true; text: "Helpers: " + root._ex.helpers.join(", ") }
        }
    }
}
