import QtQuick

// The set editor (LG-2 → Edit): weight, reps or seconds, reps in reserve,
// type and a note. Saving is one undoable change.
//   Nav.sheet("SetEditSheet", {setId: "…"})
Sheet {
    id: root
    property string setId: ""
    property var info: ({})
    property real weight: 0
    property int reps: 0
    property int seconds: 0
    property int rir: -1
    property string type: "working"
    title: info.name ? "Edit " + info.name : "Edit set"

    Component.onCompleted: {
        info = LogVM.setInfo(setId)
        if (!info.id) return
        weight = info.weight; reps = info.reps; seconds = info.seconds; rir = info.rir; type = info.type
        note.text = info.note
    }

    Txt { width: parent.width; muted: true; visible: !root.info.id; text: "This set isn't in the log any more." }

    Column {
        width: parent.width; spacing: Theme.m
        visible: !!root.info.id

        Stepper {
            value: root.weight; step: root.info.step || 5; from: 0; to: 2500
            display: root.weight > 0 ? root.weight + " " + App.units : "body"
            label: "Weight"
            onMoved: v => root.weight = v
        }
        Stepper {
            visible: !root.info.timed
            value: root.reps; step: 1; from: 1; to: 1000
            display: String(root.reps); label: "Reps"
            onMoved: v => root.reps = Math.round(v)
        }
        Stepper {
            visible: !!root.info.timed
            value: root.seconds; step: 5; from: 1; to: 36000
            display: root.seconds + " s"; label: "Seconds held"
            onMoved: v => root.seconds = Math.round(v)
        }
        Stepper {
            value: root.rir; step: 1; from: -1; to: 10
            display: root.rir < 0 ? "–" : String(root.rir)
            label: "Reps in reserve (– = not noted)"
            editable: false
            onMoved: v => root.rir = Math.round(v)
        }
        Row {
            spacing: Theme.s
            Chip { text: "Working set"; checked: root.type !== "warmup"; onClicked: root.type = "working" }
            Chip { text: "Warm-up"; checked: root.type === "warmup"; onClicked: root.type = "warmup" }
        }
        Field { id: note; label: "Note"; placeholder: "Optional" }
    }

    footer: PrimaryButton {
        text: "SAVE"
        enabled: !!root.info.id
        onClicked: {
            const ok = LogVM.updateSet(root.setId, {weight: root.weight, reps: root.reps, seconds: root.seconds,
                                                    rir: root.rir, type: root.type, note: note.text})
            root.close()
            if (ok) Nav.snack("Set changed", "Undo", () => App.undo())
            else Nav.snack("That set can't be saved: check the numbers.")
        }
    }
}
