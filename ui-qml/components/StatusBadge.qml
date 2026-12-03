import QtQuick

// Icon + word + colour (G13): status below | ok | above.
Row {
    property string status: "ok"
    property string text: status === "below" ? "Below" : status === "above" ? "Above" : "On target"
    spacing: 4
    readonly property color _c: status === "below" ? Theme.statusBelow : status === "above" ? Theme.statusAbove : Theme.statusOn
    Text { text: parent.status === "below" ? "▼" : parent.status === "above" ? "▲" : "✓"; color: parent._c; font.pixelSize: 12; font.bold: true }
    Text { text: parent.text; color: Theme.ink; font.pixelSize: 12; font.bold: true }
}
