import QtQuick

// Three (or more) equal tiles: big number + word.  StatRow { stats: [{value: "12", label: "sets"}, …] }
Row {
    id: root
    property var stats: []
    width: parent ? parent.width : 0
    spacing: Theme.s
    Repeater {
        model: root.stats
        Rectangle {
            required property var modelData
            width: (root.width - Theme.s * (root.stats.length - 1)) / Math.max(1, root.stats.length)
            height: 64; radius: Theme.radius; color: Theme.surfaceVariant
            Column {
                anchors.centerIn: parent
                Txt { anchors.horizontalCenter: parent.horizontalCenter; kind: "number"; text: String(modelData.value) }
                Txt { anchors.horizontalCenter: parent.horizontalCenter; kind: "caption"; muted: true; text: modelData.label }
            }
        }
    }
}
