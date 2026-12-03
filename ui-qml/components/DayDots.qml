import QtQuick

// Seven letter circles; filled = done.  DayDots { days: [{letter: "M", on: true, today: false}, …] }
Row {
    id: root
    property var days: []
    spacing: 4
    Repeater {
        model: root.days
        Rectangle {
            required property var modelData
            width: 22; height: 22; radius: 11
            color: modelData.on ? Theme.primary : Theme.surfaceVariant
            border.width: modelData.today ? 2 : 0
            border.color: Theme.ink
            Text {
                anchors.centerIn: parent
                text: modelData.letter
                color: modelData.on ? Theme.inkOnPrimary : Theme.inkMuted
                font.pixelSize: 11; font.bold: true
            }
        }
    }
}
