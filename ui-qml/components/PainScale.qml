import QtQuick

// 0–10 pain chips. `value` -1 = nothing picked yet (pain is never pre-picked).
Flow {
    id: root
    property int value: -1
    signal picked(int level)
    width: parent ? parent.width : 0
    spacing: Theme.s
    Repeater {
        model: 11
        Chip {
            required property int index
            compact: true
            text: String(index)
            checked: root.value === index
            Accessible.name: index + " out of 10"
            onClicked: { root.value = index; root.picked(index) }
        }
    }
}
