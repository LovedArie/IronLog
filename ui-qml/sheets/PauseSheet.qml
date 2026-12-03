import QtQuick

// Pause (YU-4, ADR-022): life happens. Nothing fades while paused and the
// streak is kept. Caps: exams 21 · sick 14 · injured 42 · travel 21 days.
//
//   Nav.sheet("PauseSheet")                     Nav.sheet("PauseSheet", {reason: "exams"})
Sheet {
    id: root
    property string reason: "exams"
    property int days: 7
    property var running: { App.watch(App.rev); return GameVM.pause() }
    readonly property int cap: GameVM.pauseCap(reason)
    readonly property var reasons: ["exams", "sick", "injured", "travel"]
    function label(r) { return r.charAt(0).toUpperCase() + r.slice(1) }
    function pick(r) { reason = r; days = Math.min(days, GameVM.pauseCap(r)) }
    title: "Pause"

    Txt { width: parent.width; text: "Nothing fades while paused, and your streak is kept." }
    Card {
        visible: root.running.active === true
        accent: "info"
        Txt { width: parent.width; kind: "label"; text: visible ? "Paused now · " + root.running.label + " · until " + root.running.endLabel : "" }
        Btn {
            text: "End pause"
            onClicked: { GameVM.endPause(); root.close(); Nav.snack("Pause ended", "Undo", () => App.undo()) }
        }
    }
    Flow {
        width: parent.width; spacing: Theme.s
        Repeater {
            model: root.reasons
            Chip {
                required property string modelData
                text: root.label(modelData); checked: root.reason === modelData
                onClicked: root.pick(modelData)
            }
        }
    }
    Stepper {
        value: root.days; from: 1; to: root.cap; step: 1
        display: root.days + (root.days === 1 ? " day" : " days")
        onMoved: v => root.days = Math.round(v)
    }
    Txt {
        width: parent.width; kind: "label"; muted: true
        text: "Up to " + root.cap + " days for " + (root.reason === "exams" ? "exams" : root.reason === "travel" ? "travel" : "being " + root.reason) + ". "
            + GameVM.pauseQuestText(root.reason)
            + (root.reason === "exams" ? " The morning stretch stays." : "")
    }
    footer: PrimaryButton {
        text: root.running.active === true ? "START A NEW PAUSE" : "START PAUSE"
        onClicked: {
            GameVM.startPause(root.reason, root.days)
            const text = "Paused · " + root.label(root.reason) + " · " + root.days + (root.days === 1 ? " day" : " days")
            root.close()
            Nav.snack(text, "Undo", () => App.undo())
        }
    }
}
