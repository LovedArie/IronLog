import QtQuick

// Edit a logged set of the running session (SS-1 "tap a done set").
// Open with {set: {id, weight, unit, reps, seconds, rir}, name: "Box squat", number: 2}.
Sheet {
    id: root
    property var set: ({})
    property string name: ""
    property int number: 1
    property real weight: set.weight || 0
    property int reps: set.reps || 0
    property int seconds: set.seconds || 0
    property int rir: set.rir === undefined ? -1 : set.rir
    readonly property bool timed: (set.seconds || 0) > 0
    title: name + " · " + (timed ? "hold " : "set ") + number

    Stepper {
        value: root.weight; step: root.set.unit === "kg" ? 2.5 : 5; from: 0; to: 2500
        display: root.weight > 0 ? root.weight + " " + (root.set.unit || "lb") : "Body weight"
        label: "weight"
        onMoved: v => root.weight = v
    }
    Stepper {
        visible: !root.timed
        value: root.reps; from: 1; to: 100
        display: root.reps + " reps"
        onMoved: v => root.reps = v
    }
    Stepper {
        visible: root.timed
        value: root.seconds; step: 5; from: 1; to: 3600
        display: root.seconds + " s"
        onMoved: v => root.seconds = v
    }
    Stepper {
        value: root.rir; from: -1; to: 10
        editable: false
        display: root.rir < 0 ? "—" : String(root.rir)
        label: "reps in reserve (optional)"
        onMoved: v => root.rir = v
    }

    footer: [
        PrimaryButton {
            text: "SAVE"
            onClicked: { SessionVM.editSet(root.set.id, root.weight, root.reps, root.seconds, root.rir); root.close() }
        },
        Btn {
            kind: "danger"; fill: true; text: "Delete set"
            onClicked: {
                SessionVM.deleteSet(root.set.id)
                root.close()
                Nav.snack("Set deleted", "Undo", function() { App.undo() })
            }
        }
    ]
}
