import QtQuick

// The form check of an exercise: per body part how it should be (back flat or
// rounded, how far apart the feet, what to tighten) and the mistake to avoid.
// The numbers match the dots on the how-to picture (HowImage.marks).
Column {
    id: root
    property var points: []                  // App.exercise(id).form
    property bool numbered: true             // false: no picture with dots next to the list
    width: parent ? parent.width : 0
    spacing: Theme.s
    Repeater {
        model: root.points
        Row {
            id: row
            required property var modelData
            required property int index
            width: root.width; spacing: Theme.s
            FormMark { n: root.numbered ? row.index + 1 : 0; scale: root.numbered ? 1 : 0.5 }
            Column {
                width: parent.width - 22 - Theme.s
                Txt { width: parent.width; rich: true; text: "<b>" + row.modelData.part + ":</b> " + row.modelData.text }
                Txt {
                    visible: (row.modelData.avoid || "") !== ""
                    width: parent.width; kind: "label"; color: Theme.danger
                    text: "✕ Avoid: " + (row.modelData.avoid || "")
                }
            }
        }
    }
}
