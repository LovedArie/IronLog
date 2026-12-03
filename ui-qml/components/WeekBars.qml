import QtQuick

// Four bars: 3 weeks ago → this week (this week darker).  WeekBars { values: [6, 8, 9, 4]; unit: "sets" }
Row {
    id: root
    property var values: [0, 0, 0, 0]
    property string unit: ""
    property var captions: ["3 wk ago", "2 wk", "last wk", "this wk"]
    width: parent ? parent.width : 0
    spacing: Theme.s
    readonly property real _max: Math.max(1, Math.max.apply(null, values))
    Repeater {
        model: root.values.length
        Column {
            required property int index
            width: (root.width - Theme.s * (root.values.length - 1)) / root.values.length
            spacing: 2
            Item {
                width: parent.width; height: 64
                Rectangle {
                    anchors.bottom: parent.bottom; anchors.horizontalCenter: parent.horizontalCenter
                    width: parent.width * 0.6; radius: 4
                    height: Math.max(2, 60 * root.values[parent.parent.index] / root._max)
                    color: parent.parent.index === root.values.length - 1 ? Theme.series : Theme.tint(Theme.series, 0.45)
                }
            }
            Txt { width: parent.width; kind: "label"; horizontalAlignment: Text.AlignHCenter; text: root.values[parent.index] + (root.unit ? " " + root.unit : "") }
            Txt { width: parent.width; kind: "caption"; muted: true; horizontalAlignment: Text.AlignHCenter; text: root.captions[parent.index] || "" }
        }
    }
}
