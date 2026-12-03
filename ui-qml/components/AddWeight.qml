import QtQuick

// "Add another weight": a dumbbell that is not among the usual chips
// (heavier than 50 lb, or in between like 12.5). Typed in the training unit.
//   AddWeight { units: "lb"; onAdd: lb => … }     // lb is 0.5-rounded pounds
Column {
    id: root
    property string units: "lb"
    property real weight: units === "kg" ? 30 : 55
    signal add(real lb)
    width: parent ? parent.width : 0
    spacing: Theme.s
    onUnitsChanged: weight = units === "kg" ? 30 : 55

    Txt { kind: "label"; text: "Another weight (heavier, or in between)" }
    Stepper {
        value: root.weight; step: root.units === "kg" ? 0.5 : 2.5; from: 1; to: root.units === "kg" ? 135 : 300
        display: root.weight + " " + root.units; label: "Tap the number to type it"
        onMoved: v => root.weight = Math.round(v * 10) / 10
    }
    Btn {
        kind: "tonal"; text: "Add " + root.weight + " " + root.units
        onClicked: {
            const lb = ProfileVM.dumbbellLb(root.weight, root.units)
            if (lb > 0) root.add(lb)
        }
    }
}
