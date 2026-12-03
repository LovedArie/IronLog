import QtQuick

// "Why?" — title, 3–5 short lines, the source, GOT IT (shared pattern).
Sheet {
    id: root
    property var lines: []
    property string source: ""
    title: "Why?"
    Repeater {
        model: root.lines
        Row {
            required property string modelData
            width: parent.width; spacing: Theme.s
            Txt { text: "•"; muted: true }
            Txt { width: parent.width - 20; text: parent.modelData }
        }
    }
    Txt { width: parent.width; kind: "caption"; muted: true; text: root.source !== "" ? "Source: " + root.source : ""; visible: text !== "" }
    footer: PrimaryButton { text: "GOT IT"; onClicked: root.close() }
}
