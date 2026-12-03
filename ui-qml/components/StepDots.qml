import QtQuick

// Progress through a wizard: StepDots { count: 4; index: 1 }
Row {
    property int count: 3
    property int index: 0
    property bool stretch: false           // fill the width (first run)
    spacing: 6
    Repeater {
        model: parent.count
        Rectangle {
            required property int index
            width: parent.stretch ? (parent.width - 6 * (parent.count - 1)) / parent.count : 28
            height: 6; radius: 3
            color: index <= parent.index ? Theme.primary : Theme.surfaceVariant
        }
    }
}
