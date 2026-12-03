import QtQuick

// Training calendar: one column per week, Monday on top; darker = more
// kinds of training that day (YU-3). One hue, so it works without colour vision.
//   TrainingHeatMap { weeks: 12 }
Item {
    id: root
    property int weeks: 12
    property var cells: { App.watch(App.rev); return GameVM.heat(weeks) }
    readonly property real gap: 3
    readonly property real labelW: 16
    readonly property real cell: Math.max(4, Math.min(22, (width - labelW - gap * (weeks - 1)) / weeks))
    readonly property int activeCount: { let n = 0; for (const c of cells) if (c.level > 0) ++n; return n }
    width: parent ? parent.width : 0
    implicitHeight: 7 * cell + 6 * gap
    height: implicitHeight
    Accessible.role: Accessible.Graphic
    Accessible.name: "Training days over " + weeks + " weeks: " + activeCount + " days with training"

    Repeater {
        model: ["M", "", "W", "", "F", "", "S"]
        Text {
            required property int index
            required property string modelData
            x: 0; y: index * (root.cell + root.gap); height: root.cell
            verticalAlignment: Text.AlignVCenter
            text: modelData; color: Theme.inkMuted; font.pixelSize: 10
        }
    }
    Repeater {
        model: root.cells
        Rectangle {
            required property var modelData
            required property int index
            x: root.labelW + Math.floor(index / 7) * (root.cell + root.gap)
            y: (index % 7) * (root.cell + root.gap)
            width: root.cell; height: root.cell; radius: 3
            visible: !modelData.future
            color: modelData.level <= 0 ? Theme.surfaceVariant : Theme.tint(Theme.series, 0.3 + 0.23 * modelData.level)
            border.width: modelData.date === App.today ? 2 : 0
            border.color: Theme.ink
        }
    }
}
