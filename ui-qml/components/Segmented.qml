import QtQuick

// Segmented control: Segmented { labels: ["Strength", "Body"]; index: 0; onPicked: i => … }
Rectangle {
    id: root
    property var labels: []
    property int index: 0
    signal picked(int index)
    width: parent ? parent.width : 0
    implicitHeight: 48
    radius: height / 2
    color: Theme.surfaceVariant
    Row {
        anchors.fill: parent; anchors.margins: 4; spacing: 4
        Repeater {
            model: root.labels
            Rectangle {
                required property int index
                required property string modelData
                width: (parent.width - 4 * (root.labels.length - 1)) / root.labels.length
                height: parent.height
                radius: height / 2
                color: index === root.index ? Theme.surface : "transparent"
                border.width: index === root.index ? 1 : 0
                border.color: Theme.outline
                Text {
                    anchors.centerIn: parent
                    text: parent.modelData
                    color: Theme.ink
                    font.pixelSize: 14; font.weight: Font.DemiBold
                }
                Accessible.role: Accessible.RadioButton
                Accessible.name: modelData
                id: seg
                function pick() { root.index = seg.index; root.picked(seg.index) }
                activeFocusOnTab: true
                Keys.onReturnPressed: pick()
                Keys.onEnterPressed: pick()
                Keys.onSpacePressed: pick()
                Keys.onLeftPressed: { const n = nextItemInFocusChain(false); if (n && n.parent === seg.parent) n.forceActiveFocus(Qt.BacktabFocusReason) }
                Keys.onRightPressed: { const n = nextItemInFocusChain(true); if (n && n.parent === seg.parent) n.forceActiveFocus(Qt.TabFocusReason) }
                FocusRing { anchors.margins: -1 }
                Hit { onClicked: seg.pick() }
            }
        }
    }
}
