import QtQuick

// LG-3 Add sheet: log something by hand, for today or an earlier day.
// First the choices, then one short form.
//   Nav.sheet("AddSheet", {iso: "2026-11-22"})
Sheet {
    id: root
    property string iso: App.today
    property string mode: ""                 // "" = the choices | strength | cardio | sport | stretch
    readonly property string dayName: App.dayLabel(iso)
    readonly property string sport: LogVM.sportName()
    title: mode === "" ? "Add to " + dayName
         : (mode === "strength" ? "Strength" : mode === "cardio" ? "Cardio" : mode === "sport" ? sport : "Stretch") + " · " + dayName

    // ---- strength form state ----
    property string exId: ""
    property var last: ({})
    property real weight: 0
    property int reps: 8
    property int seconds: 30
    property int setCount: 3
    function pick(id) {
        exId = id
        last = LogVM.lastSet(id)
        weight = last.weight; reps = last.reps; seconds = last.seconds
    }
    // ---- cardio / sport / stretch form state ----
    readonly property bool mph: LogVM.speedUnit() === "mph"
    property int minutes: 30
    property real speed: 0
    property real incline: 0
    property string feel: ""
    property string intensity: "medium"
    property string routine: "morning"
    function start(m) {
        mode = m
        if (m === "cardio") {
            minutes = 30
            const kmh = parseFloat(App.kv("cardio.speedKmh", "4.5")) || 4.5
            speed = Math.round((mph ? kmh / 1.609344 : kmh) * 10) / 10
            incline = parseFloat(App.kv("cardio.incline", "0")) || 0
        } else if (m === "sport") minutes = 60
        else if (m === "stretch") minutes = 10
    }
    function done(ok, what) {
        root.close()
        if (ok) Nav.snack(what + " added to " + dayName, "Undo", () => App.undo())
        else Nav.snack("That can't be saved: check the numbers.")
    }

    // ---- the choices ----
    Column {
        width: parent.width
        visible: root.mode === ""
        ListRow { divider: false; title: "Strength"; subtitle: "Sets of one exercise"; chevron: true; onClicked: root.start("strength") }
        ListRow { title: "Cardio"; subtitle: "Zone 2 walk: minutes, speed, incline"; chevron: true; onClicked: root.start("cardio") }
        ListRow { title: root.sport; subtitle: "Minutes and how hard it was"; chevron: true; onClicked: root.start("sport") }
        ListRow { title: "Stretch"; subtitle: "Minutes of a routine"; chevron: true; onClicked: root.start("stretch") }
        ListRow {
            title: "Body check-in"; subtitle: "Weight and waist"; chevron: true
            onClicked: { const day = root.iso; root.close(); Nav.sheet("CheckInSheet", {iso: day}) }
        }
    }

    // ---- strength: pick the exercise, then the sets ----
    Column {
        width: parent.width; spacing: Theme.s
        visible: root.mode === "strength" && root.exId === ""
        Field { id: search; placeholder: "Search exercises" }
        Txt { width: parent.width; kind: "over"; text: search.text.trim() === "" ? "Your exercises" : "Matches" }
        Repeater {
            model: {
                const q = search.text.trim().toLowerCase()
                if (q === "") {
                    const mine = ProgressVM.trainedExercises().slice(0, 8)
                    return mine.length > 0 ? mine : App.exercises().slice(0, 8)
                }
                return App.exercises().filter(e => e.name.toLowerCase().indexOf(q) >= 0).slice(0, 12)
            }
            ListRow {
                required property var modelData
                required property int index
                divider: index > 0
                title: modelData.name
                chevron: true
                onClicked: root.pick(modelData.id)
            }
        }
        Txt {
            width: parent.width; kind: "caption"; muted: true
            text: search.text.trim() === "" ? "Type to search all exercises." : ""
            visible: text !== ""
        }
    }
    Column {
        width: parent.width; spacing: Theme.m
        visible: root.mode === "strength" && root.exId !== ""
        Item {
            width: parent.width; height: Theme.tap
            Txt { anchors { left: parent.left; right: change.left; verticalCenter: parent.verticalCenter } kind: "title"; text: App.exerciseName(root.exId); elide: Text.ElideRight; wrapMode: Text.NoWrap }
            Btn { id: change; anchors { right: parent.right; verticalCenter: parent.verticalCenter } kind: "text"; text: "Change"; onClicked: root.exId = "" }
        }
        Txt {
            width: parent.width; kind: "caption"; muted: true
            text: root.last.lastText ? root.last.lastText : "First time: pick a weight you could do 2 more reps with."
        }
        Stepper {
            value: root.weight; step: root.last.step || 5; from: 0; to: 2500
            display: root.weight > 0 ? root.weight + " " + App.units : "body"; label: "Weight"
            onMoved: v => root.weight = v
        }
        Stepper {
            visible: !root.last.timed
            value: root.reps; step: 1; from: 1; to: 1000
            display: String(root.reps); label: "Reps per set"
            onMoved: v => root.reps = Math.round(v)
        }
        Stepper {
            visible: !!root.last.timed
            value: root.seconds; step: 5; from: 1; to: 36000
            display: root.seconds + " s"; label: "Seconds per set"
            onMoved: v => root.seconds = Math.round(v)
        }
        Stepper {
            value: root.setCount; step: 1; from: 1; to: 10
            display: String(root.setCount); label: root.setCount === 1 ? "Set" : "Sets"
            onMoved: v => root.setCount = Math.round(v)
        }
    }

    // ---- cardio ----
    Column {
        width: parent.width; spacing: Theme.m
        visible: root.mode === "cardio"
        Stepper {
            value: root.minutes; step: 5; from: 5; to: 600
            display: root.minutes + " min"; label: "Time"
            onMoved: v => root.minutes = Math.round(v)
        }
        Stepper {
            value: root.speed; step: 0.1; from: 0; to: 30
            display: root.speed > 0 ? root.speed.toFixed(1) + " " + LogVM.speedUnit() : "–"; label: "Speed (– = not noted)"
            onMoved: v => root.speed = Math.round(v * 10) / 10
        }
        Stepper {
            value: root.incline; step: 0.5; from: 0; to: 40
            display: root.incline + " %"; label: "Incline"
            onMoved: v => root.incline = Math.round(v * 2) / 2
        }
        Txt { width: parent.width; kind: "label"; text: "How did it feel?" }
        Flow {
            width: parent.width; spacing: Theme.s
            Chip { text: "Too easy"; checked: root.feel === "easy"; onClicked: root.feel = checked ? "" : "easy" }
            Chip { text: "About right"; checked: root.feel === "right"; onClicked: root.feel = checked ? "" : "right" }
            Chip { text: "Too hard"; checked: root.feel === "hard"; onClicked: root.feel = checked ? "" : "hard" }
        }
    }

    // ---- sport ----
    Column {
        width: parent.width; spacing: Theme.m
        visible: root.mode === "sport"
        Stepper {
            value: root.minutes; step: 5; from: 5; to: 600
            display: root.minutes + " min"; label: "Time"
            onMoved: v => root.minutes = Math.round(v)
        }
        Txt { width: parent.width; kind: "label"; text: "How hard was it?" }
        Flow {
            width: parent.width; spacing: Theme.s
            Repeater {
                model: ["easy", "medium", "hard"]
                Chip {
                    required property string modelData
                    text: modelData.charAt(0).toUpperCase() + modelData.slice(1)
                    checked: root.intensity === modelData
                    onClicked: root.intensity = modelData
                }
            }
        }
    }

    // ---- stretch ----
    Column {
        width: parent.width; spacing: Theme.m
        visible: root.mode === "stretch"
        Flow {
            width: parent.width; spacing: Theme.s
            Repeater {
                model: LogVM.routines()
                Chip {
                    required property var modelData
                    text: modelData.title
                    checked: root.routine === modelData.id
                    onClicked: root.routine = modelData.id
                }
            }
        }
        Stepper {
            value: root.minutes; step: 1; from: 1; to: 120
            display: root.minutes + " min"; label: "Time"
            onMoved: v => root.minutes = Math.round(v)
        }
    }

    footer: [
        PrimaryButton {
            visible: root.mode !== "" && (root.mode !== "strength" || root.exId !== "")
            text: root.mode === "strength" ? "ADD " + root.setCount + (root.setCount === 1 ? " SET" : " SETS") : "ADD"
            onClicked: {
                if (root.mode === "strength")
                    root.done(LogVM.addSets(root.iso, root.exId, root.weight, root.last.timed ? 0 : root.reps,
                                            root.last.timed ? root.seconds : 0, root.setCount), App.exerciseName(root.exId))
                else if (root.mode === "cardio")
                    root.done(LogVM.addCardio(root.iso, root.minutes, root.speed, root.incline, root.feel), "Cardio")
                else if (root.mode === "sport")
                    root.done(LogVM.addSport(root.iso, root.sport, root.minutes, root.intensity), root.sport)
                else
                    root.done(LogVM.addStretch(root.iso, root.routine, root.minutes), "Stretch")
            }
        },
        Btn {
            visible: root.mode !== ""
            kind: "text"; fill: true; text: "Back to the choices"
            onClicked: { root.mode = ""; root.exId = "" }
        }
    ]
}
