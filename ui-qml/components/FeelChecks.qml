import QtQuick

// What a good rep feels like, and the sensations that mean something is off
// (docs/research/exercise-sensations.md). Shown next to the form check.
// Tick and cross carry the meaning with the words, never colour alone.
Column {
    id: root
    property var feel: []                    // App.exercise(id).feel: strings
    property var notFeel: []                 // App.exercise(id).notFeel: [{what, fix}]
    property bool showStop: true             // the one-line stop rule under the list
    width: parent ? parent.width : 0
    spacing: Theme.s
    Repeater {
        model: root.feel
        Row {
            required property string modelData
            width: root.width; spacing: Theme.s
            Txt { width: 22; horizontalAlignment: Text.AlignHCenter; color: Theme.statusOn; font.bold: true; text: "✓" }
            Txt { width: parent.width - 22 - Theme.s; text: parent.modelData }
        }
    }
    Repeater {
        model: root.notFeel
        Row {
            id: row
            required property var modelData
            width: root.width; spacing: Theme.s
            Txt { width: 22; horizontalAlignment: Text.AlignHCenter; color: Theme.danger; font.bold: true; text: "✕" }
            Column {
                width: parent.width - 22 - Theme.s
                Txt { width: parent.width; rich: true; text: "<b>Not:</b> " + row.modelData.what }
                Txt { width: parent.width; kind: "label"; muted: true; text: row.modelData.fix }
            }
        }
    }
    Txt {
        visible: root.showStop && root.feel.length + root.notFeel.length > 0
        width: parent.width; kind: "caption"; muted: true
        text: "Working muscles burn and tire; that fades in a minute. Stop for sharp pain, pain in a joint, "
            + "tingling or numbness, dizziness, or chest pain."
    }
}
