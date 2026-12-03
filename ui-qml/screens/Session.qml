import QtQuick

// SS-1…SS-3 the guided session: log each set with as few taps as possible.
// All state lives in SessionVM, so minimising (‹) loses nothing and the
// timers keep running from their stored end times.
AppScreen {
    id: root
    readonly property int rev: SessionVM.rev
    readonly property var v: rev >= 0 ? SessionVM.view() : ({})
    readonly property bool live: v.active === true
    readonly property var item: live ? v.item : ({done: [], sets: 0, kind: "reps", name: "", exerciseId: ""})
    readonly property bool isHold: item.kind === "hold"
    readonly property var hold: live ? v.hold : ({phase: "idle", endsAt: 0, startedAt: 0})
    readonly property real now: SessionVM.now
    readonly property int restLeft: live && v.restEndsMs > 0 ? Math.max(0, Math.ceil((v.restEndsMs - now) / 1000)) : 0
    readonly property int count: hold.phase === "countdown" ? Math.max(1, Math.ceil((hold.endsAt - now) / 1000)) : 0
    readonly property var ex: App.exercise(item.exerciseId)
    property bool extras: false                // the RIR · type · note expander
    onCountChanged: if (count > 0) App.beep()  // 3-2-1

    title: live ? App.fmtTime(Math.max(0, Math.floor((now - v.startMs) / 1000))) : "Session"
    subtitle: live ? v.setsLogged + " of " + v.setsTotal + " sets" : ""
    backAction: function() { Nav.home(0) }     // minimise: Today shows the mini bar
    actions: Btn { text: "Finish"; visible: root.live; onClicked: Nav.sheet("FinishSheet") }

    // G9: the screen stays on while this screen is open.
    Component.onCompleted: App.keepScreenOn(true)
    Component.onDestruction: App.keepScreenOn(false)

    function weightText(w, unit) { return w > 0 ? App.fmtWeight(w, unit) : "Body weight" }
    function setText(s) { return s.seconds > 0 ? s.seconds + " s" : weightText(s.weight, s.unit) + " × " + s.reps }
    function primaryText() {
        if (item.allDone) return v.isLast ? "FINISH SESSION" : "NEXT: " + v.nextName.toUpperCase() + "  ›"
        if (isHold) {
            if (hold.phase === "holding") return "STOP & LOG  " + App.fmtTime(Math.max(0, Math.floor((now - hold.startedAt) / 1000)))
            if (hold.phase === "countdown") return "GET READY…"
            return "START HOLD " + (item.next + 1)
        }
        return "LOG SET " + (item.next + 1) + ":  " + weightText(item.curWeight, item.unit) + " × " + item.curReps
    }
    function primaryTap() {
        if (item.allDone) { if (v.isLast) Nav.sheet("FinishSheet"); else SessionVM.next(); return }
        if (isHold) { if (hold.phase === "holding") SessionVM.holdStop(); else SessionVM.holdStart(); return }
        SessionVM.logSet()
        App.haptic(0)
        extras = false
    }

    EmptyState {
        visible: !root.live
        text: "No session is running. Start one from Train now."
    }

    // ---- which exercise ----
    Item {
        visible: root.live
        width: parent.width; height: Theme.xl
        Txt { anchors.verticalCenter: parent.verticalCenter; kind: "label"; muted: true; text: root.live ? (root.v.index + 1) + " of " + root.v.count : "" }
        Badge { anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                kind: "new"; text: "NEW"; visible: root.item.isNew === true }
    }
    Item {
        visible: root.live
        width: parent.width; height: Math.max(nameTxt.height, whyBtn.height)
        Txt {
            id: nameTxt
            anchors { left: parent.left; right: whyBtn.left; rightMargin: Theme.s; verticalCenter: parent.verticalCenter }
            kind: "headline"; text: root.item.name
        }
        WhyButton {
            id: whyBtn
            anchors { right: parent.right; verticalCenter: parent.verticalCenter }
            visible: (root.item.why || "") !== ""
            title: "Why " + root.item.name + "?"
            lines: [root.item.why || "", root.item.cue || ""].filter(function(s) { return s !== "" })
        }
    }
    Txt { visible: root.live && (root.item.why || "") !== ""; width: parent.width; kind: "label"; muted: true; text: "why: " + (root.item.why || "") }
    Txt { visible: root.live && (root.item.lastText || "") !== ""; width: parent.width; kind: "label"; muted: true; text: "Last time: " + (root.item.lastText || "") }

    // ---- how it looks, which muscles ----
    Card {
        visible: root.live && (root.ex.hasPicture === true || root.ex.hasDiagram === true)
        tappable: true
        padding: Theme.s
        Accessible.role: Accessible.Button
        Accessible.name: "How to do " + root.item.name
        onClicked: Nav.sheet("HowToSheet", {exerciseId: root.item.exerciseId})
        Row {
            width: parent.width; spacing: Theme.s
            ClipView { width: (parent.width - Theme.s) / 2; exerciseId: root.item.exerciseId; playing: false }
            MuscleDiagram { width: (parent.width - Theme.s) / 2; exerciseId: root.item.exerciseId; showLegend: false }
        }
        Txt {
            width: parent.width; kind: "caption"; muted: true
            text: {
                const parts = []
                if (root.ex.main && root.ex.main.length) parts.push("Main: " + root.ex.main.join(", "))
                if (root.ex.helpers && root.ex.helpers.length) parts.push("Helps: " + root.ex.helpers.join(", "))
                parts.push("Tap for how-to")
                return parts.join(" · ")
            }
        }
    }

    // ---- SS-3 timed hold ----
    Card {
        visible: root.live && root.isHold
        RingTimer {
            anchors.horizontalCenter: parent.horizontalCenter
            readonly property real holdTotal: Math.max(1, root.item.curSeconds || 1)
            readonly property real holdLeft: root.hold.phase === "holding" ? Math.max(0, (root.hold.endsAt - root.now) / 1000) : holdTotal
            progress: holdLeft / holdTotal
            text: root.hold.phase === "countdown" ? String(root.count) : App.fmtTime(Math.ceil(holdLeft))
            caption: "of " + App.fmtTime(holdTotal)
        }
        Txt {
            width: parent.width; horizontalAlignment: Text.AlignHCenter; kind: "title"
            text: root.item.allDone ? "All holds done" : "hold " + (root.item.next + 1) + " of " + root.item.sets
        }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: Theme.s
            Btn { text: "−5 s"; enabled: root.hold.phase === "idle" && root.item.curSeconds > 5; onClicked: SessionVM.setHoldSeconds(root.item.curSeconds - 5) }
            Btn { text: "+5 s"; enabled: root.hold.phase === "idle"; onClicked: SessionVM.setHoldSeconds(root.item.curSeconds + 5) }
        }
        Txt {
            width: parent.width; horizontalAlignment: Text.AlignHCenter; kind: "caption"; muted: true
            text: "3-2-1 before the start · a sound and a buzz at 0:00"
        }
    }

    // ---- SS-1 set table ----
    Card {
        visible: root.live
        spacing: 0
        Item {
            width: parent.width; height: Theme.xl
            Txt { x: 0; width: 40; kind: "over"; text: root.isHold ? "Hold" : "Set" }
            Txt { x: 44; kind: "over"; text: "Target" }
            Txt { x: parent.width * 0.55; kind: "over"; text: "Done" }
        }
        Repeater {
            model: root.live ? Math.max(root.item.sets, root.item.done.length) : 0
            Column {
                id: rowCol
                required property int index
                readonly property var done: index < root.item.done.length ? root.item.done[index] : null
                readonly property bool open: !root.isHold && done === null && index === root.item.next && !root.item.allDone
                width: parent.width
                Rectangle { width: parent.width; height: 1; color: Theme.surfaceVariant }
                Item {
                    width: parent.width; height: Theme.tap
                    Accessible.role: rowCol.done ? Accessible.Button : Accessible.StaticText
                    Accessible.name: (root.isHold ? "Hold " : "Set ") + (rowCol.index + 1) + (rowCol.done ? ", done: " + root.setText(rowCol.done) + ". Edit" : "")
                    Txt { x: 0; width: 40; anchors.verticalCenter: parent.verticalCenter; kind: rowCol.open ? "title" : "body"; text: String(rowCol.index + 1) }
                    Txt {
                        x: 44; anchors.verticalCenter: parent.verticalCenter; muted: true
                        text: root.isHold ? root.item.seconds + " s" : root.weightText(root.item.weight, root.item.unit) + " × " + root.item.reps
                    }
                    Txt {
                        x: parent.width * 0.55; anchors.verticalCenter: parent.verticalCenter
                        text: rowCol.done ? root.setText(rowCol.done) : "—"
                    }
                    Badge { anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                kind: "pr"; text: "PR"; visible: rowCol.done !== null && rowCol.done.pr === true }
                    Txt { anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                text: "✓"; color: Theme.statusOn; visible: rowCol.done !== null && rowCol.done.pr !== true }
                    MouseArea {
                        anchors.fill: parent
                        enabled: rowCol.done !== null
                        onClicked: Nav.sheet("SessionSetSheet", {set: rowCol.done, name: root.item.name, number: rowCol.index + 1})
                    }
                }
                // The open set: two steppers, ready to log.
                Column {
                    visible: rowCol.open
                    width: parent.width; spacing: Theme.s
                    bottomPadding: Theme.s
                    Stepper {
                        value: root.item.curWeight || 0
                        step: root.item.unit === "kg" ? 2.5 : 5; from: 0; to: 2500
                        display: root.weightText(value, root.item.unit)
                        onMoved: v => {
                            if (Math.abs(Math.abs(v - value) - step) < 0.01) SessionVM.stepWeight(v > value ? 1 : -1)
                            else SessionVM.setWeight(v)
                        }
                    }
                    Stepper {
                        value: root.item.curReps || 1
                        from: 1; to: 100
                        display: value + " reps"
                        onMoved: v => SessionVM.setReps(v)
                    }
                    Btn {
                        kind: "text"
                        text: root.extras ? "RIR · type · note ⌃" : "RIR · type · note ⌄"
                        onClicked: root.extras = !root.extras
                    }
                    Column {
                        visible: root.extras
                        width: parent.width; spacing: Theme.s
                        Stepper {
                            value: root.item.curRir === undefined ? -1 : root.item.curRir
                            from: -1; to: 10; editable: false
                            display: value < 0 ? "—" : String(value)
                            label: "reps in reserve (optional)"
                            onMoved: v => SessionVM.setExtra(v, root.item.curType, root.item.curNote)
                        }
                        Flow {
                            width: parent.width; spacing: Theme.s
                            Repeater {
                                model: [["working", "Working"], ["warm-up", "Warm-up"], ["drop", "Drop set"]]
                                Chip {
                                    required property var modelData
                                    text: modelData[1]
                                    checked: root.item.curType === modelData[0]
                                    onClicked: SessionVM.setExtra(root.item.curRir, modelData[0], root.item.curNote)
                                }
                            }
                        }
                        Field {
                            placeholder: "Note for this set"
                            text: root.item.curNote || ""
                            onEdited: t => SessionVM.setExtra(root.item.curRir, root.item.curType, t)
                        }
                    }
                }
            }
        }
    }

    footer: [
        // SS-2 rest: the time comes from a stored end time (G10).
        Rectangle {
            visible: root.live && root.v.restEndsMs > 0
            width: parent.width
            height: visible ? restCol.implicitHeight + 2 * Theme.m : 0
            radius: Theme.radius
            color: root.restLeft > 0 ? Theme.surfaceVariant : Theme.tint(Theme.statusOn, 0.18)
            Column {
                id: restCol
                x: Theme.m; y: Theme.m
                width: parent.width - 2 * Theme.m
                spacing: Theme.s
                Item {
                    width: parent.width; height: restNum.height
                    Txt { anchors.verticalCenter: parent.verticalCenter; kind: "over"; text: "Rest" }
                    Txt { id: restNum; anchors.right: parent.right; kind: "number"; text: root.restLeft > 0 ? App.fmtTime(root.restLeft) : "Go!" }
                }
                Bar { value: root.live && root.v.restTotalMs > 0 ? Math.max(0, root.v.restEndsMs - root.now) / root.v.restTotalMs : 0 }
                Item {
                    width: parent.width; height: Theme.tap
                    Row {
                        spacing: Theme.s
                        Btn { text: "−15 s"; onClicked: SessionVM.restAdjust(-15) }
                        Btn { text: "+15 s"; onClicked: SessionVM.restAdjust(15) }
                    }
                    Btn { anchors.right: parent.right; kind: "text"; text: "Skip"; onClicked: SessionVM.restSkip() }
                }
            }
        },
        PrimaryButton {
            visible: root.live
            text: root.live ? root.primaryText() : ""
            enabled: root.hold.phase !== "countdown"
            onClicked: root.primaryTap()
        },
        Item {
            visible: root.live
            width: parent.width; height: Theme.tap
            Btn { kind: "text"; text: "‹ Prev exercise"; enabled: root.live && root.v.index > 0; onClicked: SessionVM.prev() }
            Btn { anchors.right: parent.right; kind: "text"; text: "Next exercise ›"; enabled: root.live && !root.v.isLast; onClicked: SessionVM.next() }
        }
    ]
}
