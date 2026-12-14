import QtQuick

// SS-1…SS-3 the guided session: log each set with as few taps as possible.
// All state lives in SessionVM, so minimising (‹) loses nothing and the
// timers keep running from their stored end times.
// On a wide window (from 900 dp) it is a board, not a column (UI spec 11,
// DW-4): the session's exercises · the exercise, its picture and how-to ·
// the timer, the sets and the big button. The same items, moved (Portal).
AppScreen {
    id: root
    readonly property bool wide: live && width >= 900
    readonly property bool showList: wide && width >= 1240
    readonly property bool hasPic: ex.hasPicture === true
    readonly property bool hasDia: ex.hasDiagram === true
    bare: wide
    primaryOverride: primaryBtn
    enterPrimary: true                        // Enter = the big button (UI spec DW-6)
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

    function doseText(it) {
        const each = it.kind === "hold" ? it.seconds + " s" : String(it.reps)
        return it.sets + " × " + each + (it.weight > 0 ? " · " + App.fmtWeight(it.weight, it.unit) : "")
    }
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
    Portal {
    target: headSlot; active: root.wide; shown: root.live
    spacing: 0
    Item {
        width: parent.width; height: Theme.xl
        Txt { anchors.verticalCenter: parent.verticalCenter; kind: "label"; muted: true; text: root.live ? (root.v.index + 1) + " of " + root.v.count : "" }
        Badge { anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                kind: "new"; text: "NEW"; visible: root.item.isNew === true }
    }
    Item {
        width: parent.width; height: Math.max(nameTxt.height, whyBtn.height)
        Txt {
            id: nameTxt
            anchors { left: parent.left; right: whyBtn.left; rightMargin: Theme.s; verticalCenter: parent.verticalCenter }
            kind: root.wide ? "display" : "headline"; text: root.item.name
        }
        WhyButton {
            id: whyBtn
            anchors { right: parent.right; verticalCenter: parent.verticalCenter }
            visible: (root.item.why || "") !== ""
            title: "Why " + root.item.name + "?"
            lines: [root.item.why || "", root.item.cue || ""].filter(function(s) { return s !== "" })
        }
    }
    }   // Portal
    Txt { visible: root.live && !root.wide && (root.item.why || "") !== ""; width: parent.width; kind: "label"; muted: true; text: "why: " + (root.item.why || "") }
    Txt { visible: root.live && !root.wide && (root.item.lastText || "") !== ""; width: parent.width; kind: "label"; muted: true; text: "Last time: " + (root.item.lastText || "") }

    // ---- how it looks, which muscles (the phone; a wide window has its own) ----
    Card {
        visible: root.live && !root.wide && (root.hasPic || root.hasDia)
        tappable: true
        padding: Theme.s
        Accessible.role: Accessible.Button
        Accessible.name: "How to do " + root.item.name
        onClicked: Nav.sheet("HowToSheet", {exerciseId: root.item.exerciseId})
        Row {
            id: media
            readonly property real cell: (width - Theme.s) / 2
            width: parent.width; spacing: Theme.s
            ClipView { width: media.cell; exerciseId: root.item.exerciseId; playing: false }
            MuscleDiagram { width: media.cell; exerciseId: root.item.exerciseId; showLegend: false }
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
    Portal {
    target: timerSlot; active: root.wide; shown: root.live && root.isHold
    Card {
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
    }   // Portal

    // ---- SS-1 set table ----
    Portal {
    target: tableSlot; active: root.wide; shown: root.live
    Card {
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
                    Hit {
                        radius: Theme.s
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
    }   // Portal

    footer: [
        // SS-2 rest: the time comes from a stored end time (G10). On a wide
        // window the rest is the ring above the sets; a hold keeps this bar.
        Portal {
        target: restSlot; active: root.wide
        shown: root.live && root.v.restEndsMs > 0 && (!root.wide || root.isHold)
        Rectangle {
            width: parent.width
            height: restCol.implicitHeight + 2 * Theme.m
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
        }
        },
        Portal {
        target: primarySlot; active: root.wide; shown: root.live
        PrimaryButton {
            id: primaryBtn
            text: root.live ? root.primaryText() : ""
            enabled: root.hold.phase !== "countdown"
            onClicked: root.primaryTap()
        }
        },
        Portal {
        target: navSlot; active: root.wide; shown: root.live
        Item {
            width: parent.width; height: Theme.tap
            Btn { kind: "text"; text: "‹ Prev exercise"; enabled: root.live && root.v.index > 0; onClicked: SessionVM.prev() }
            Btn { anchors.right: parent.right; kind: "text"; text: "Next exercise ›"; enabled: root.live && !root.v.isLast; onClicked: SessionVM.next() }
        }
        }
    ]

    // ================= the wide board =================
    FocusReveal { pane: listFlick }
    FocusReveal { pane: midFlick }
    FocusReveal { pane: doFlick }
    overlay: Item {
        id: board
        anchors.fill: parent
        readonly property int gap: Theme.paneGap
        readonly property int listW: root.showList ? 280 : 0
        readonly property int doW: Math.min(440, Math.max(380, Math.round(width * 0.3)))
        readonly property bool short_: height < 760          // a low window: the rest ring is small, its buttons beside it
        readonly property int ring: short_ ? 132 : 240

        // ---- left: the whole session; a click jumps to an exercise ----
        Flickable {
            id: listFlick
            visible: root.showList
            width: board.listW
            anchors { top: parent.top; bottom: parent.bottom }
            contentHeight: listCard.height + Theme.xl
            interactive: contentHeight > height
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            Card {
                id: listCard
                width: listFlick.width
                spacing: 0
                Txt { width: parent.width; kind: "over"; bottomPadding: Theme.s; elide: Text.ElideRight; wrapMode: Text.NoWrap; text: root.v.title || "Session" }
                Repeater {
                    model: root.wide ? root.v.items : []
                    Item {
                        id: li
                        required property var modelData
                        required property int index
                        readonly property bool current: index === root.v.index
                        readonly property bool complete: modelData.done >= modelData.sets
                        width: parent.width; height: 60
                        activeFocusOnTab: true
                        Accessible.role: Accessible.Button
                        Accessible.name: modelData.name + ", " + modelData.done + " of " + modelData.sets + " sets" + (current ? ", current" : "")
                        Keys.onReturnPressed: SessionVM.goTo(index)
                        Keys.onEnterPressed: SessionVM.goTo(index)
                        Keys.onSpacePressed: SessionVM.goTo(index)
                        Rectangle {
                            visible: li.current
                            anchors { fill: parent; leftMargin: -Theme.s; rightMargin: -Theme.s }
                            radius: Theme.s; color: Theme.tint(Theme.primary, 0.16)
                        }
                        Rectangle {
                            id: dot
                            width: 28; height: 28; radius: 14
                            anchors.verticalCenter: parent.verticalCenter
                            color: li.complete ? Theme.tint(Theme.statusOn, 0.22) : li.current ? Theme.primary : "transparent"
                            border.width: li.complete || li.current ? 0 : 1; border.color: Theme.outline
                            Text {
                                anchors.centerIn: parent
                                text: li.complete ? "✓" : String(li.index + 1)
                                color: li.complete ? Theme.statusOn : li.current ? Theme.inkOnPrimary : Theme.inkMuted
                                font.pixelSize: 13; font.bold: true
                            }
                        }
                        Column {
                            anchors { left: dot.right; leftMargin: Theme.m; right: cnt.left; rightMargin: Theme.s; verticalCenter: parent.verticalCenter }
                            Txt { width: parent.width; elide: Text.ElideRight; wrapMode: Text.NoWrap; muted: li.complete && !li.current
                                  font.weight: li.current ? Font.DemiBold : Font.Normal; text: li.modelData.name }
                            Txt { width: parent.width; kind: "caption"; muted: true; elide: Text.ElideRight; wrapMode: Text.NoWrap; text: root.doseText(li.modelData) }
                        }
                        Txt { id: cnt; anchors { right: parent.right; verticalCenter: parent.verticalCenter } kind: "label"; muted: true
                              text: Math.min(li.modelData.done, li.modelData.sets) + "/" + li.modelData.sets }
                        FocusRing {}
                        Hit { radius: Theme.s; onClicked: SessionVM.goTo(li.index) }
                    }
                }
            }
        }

        // ---- middle: the exercise, how it looks, how to do it ----
        Flickable {
            id: midFlick
            x: board.listW + (root.showList ? board.gap : 0)
            width: Math.max(0, board.width - x - board.gap - board.doW)
            anchors { top: parent.top; bottom: parent.bottom }
            contentHeight: midCol.height + Theme.xl
            interactive: contentHeight > height
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            Column {
                id: midCol
                width: midFlick.width
                spacing: Theme.m
                Item { id: headSlot; width: parent.width; height: childrenRect.height }
                Row {
                    id: pics
                    readonly property int n: (root.hasPic ? 1 : 0) + (root.hasDia ? 1 : 0)
                    readonly property real cell: n === 2 ? (width - spacing) / 2 : Math.min(width, board.short_ ? 360 : 480)
                    visible: root.wide && n > 0
                    width: parent.width; spacing: Theme.m
                    Card { visible: root.hasPic; width: pics.cell; padding: Theme.s
                           ClipView { exerciseId: root.wide ? root.item.exerciseId : ""; playing: false } }
                    Card { visible: root.hasDia; width: pics.cell; padding: Theme.s
                           MuscleDiagram { exerciseId: root.wide ? root.item.exerciseId : ""; showLegend: false } }
                }
                Card {
                    visible: root.wide
                    Txt { kind: "over"; text: "How to"; visible: (root.ex.cues || []).length > 0 }
                    Repeater {
                        model: root.wide ? (root.ex.cues || []) : []
                        Row {
                            required property string modelData
                            required property int index
                            width: parent.width; spacing: Theme.s
                            Txt { width: 24; kind: "title"; muted: true; text: (parent.index + 1) + "." }
                            Txt { width: parent.width - 24 - Theme.s; kind: "title"; font.weight: Font.Normal; text: parent.modelData }
                        }
                    }
                    Txt {
                        visible: (root.ex.cues || []).length === 0 && (root.item.cue || "") !== ""
                        width: parent.width; kind: "title"; font.weight: Font.Normal; text: root.item.cue || ""
                    }
                    Txt { kind: "over"; text: "Form check"; visible: root.wide && (root.ex.form || []).length > 0 }
                    FormChecks { points: root.wide ? (root.ex.form || []) : []; numbered: false }
                    Txt { kind: "over"; text: "What you should feel"; visible: root.wide && (root.ex.feel || []).length + (root.ex.notFeel || []).length > 0 }
                    FeelChecks { feel: root.wide ? (root.ex.feel || []) : []; notFeel: root.wide ? (root.ex.notFeel || []) : [] }
                    Column {
                        width: parent.width; spacing: 2
                        Row {
                            spacing: 6; visible: (root.ex.main || []).length > 0
                            Rectangle { width: 10; height: 10; radius: 5; color: Theme.muscleMain; anchors.verticalCenter: parent.verticalCenter }
                            Txt { kind: "label"; rich: true; text: "<b>Main:</b> " + (root.ex.main || []).join(", ") }
                        }
                        Row {
                            spacing: 6; visible: (root.ex.helpers || []).length > 0
                            Rectangle { width: 10; height: 10; radius: 5; color: Theme.muscleHelper; anchors.verticalCenter: parent.verticalCenter }
                            Txt { kind: "label"; rich: true; text: "<b>Helps:</b> " + (root.ex.helpers || []).join(", ") }
                        }
                    }
                    Txt { visible: (root.item.why || "") !== ""; width: parent.width; kind: "label"; muted: true; text: "Why it's in your plan: " + (root.item.why || "") }
                }
                Card {
                    visible: root.wide && (root.item.lastText || "") !== ""
                    Txt { kind: "over"; text: "Last time" }
                    Txt { width: parent.width; kind: "number"; text: root.item.lastText || "" }
                }
            }
        }

        // ---- right: the timer, the sets, the big button — all in one place ----
        Item {
            id: doPane
            width: board.doW
            anchors { right: parent.right; top: parent.top; bottom: parent.bottom }
            Flickable {
                id: doFlick
                anchors { top: parent.top; left: parent.left; right: parent.right }
                height: Math.max(0, Math.min(doCol.height, doPane.height - doBottom.height - 2 * Theme.m))
                contentHeight: doCol.height
                interactive: contentHeight > height
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                Column {
                    id: doCol
                    width: doFlick.width
                    spacing: Theme.m
                    Item { id: timerSlot; visible: root.isHold; width: parent.width; height: childrenRect.height }
                    // Rest, as a ring you can read from the bar.
                    Card {
                        visible: root.wide && !root.isHold
                        padding: board.short_ ? Theme.m : Theme.l
                        Item {
                        width: parent.width
                        height: board.short_ ? board.ring : board.ring + Theme.m + Theme.tap
                        RingTimer {
                            id: restRing
                            readonly property bool resting: root.restLeft > 0
                            x: board.short_ ? 0 : Math.round((parent.width - width) / 2)
                            width: board.ring; height: board.ring
                            textKind: board.short_ ? "display" : "timer"
                            ringColor: resting ? Theme.primary : root.v.restEndsMs > 0 || root.item.allDone ? Theme.statusOn : Theme.surfaceVariant
                            progress: resting && root.v.restTotalMs > 0 ? Math.max(0, root.v.restEndsMs - root.now) / root.v.restTotalMs
                                    : root.v.restEndsMs > 0 || root.item.allDone ? 1 : 0
                            text: resting ? App.fmtTime(root.restLeft) : root.item.allDone ? "✓" : root.v.restEndsMs > 0 ? "Go!" : (root.item.next + 1) + "/" + root.item.sets
                            caption: resting ? "rest" : root.item.allDone ? "all sets done"
                                   : root.v.restEndsMs > 0 ? "set " + (root.item.next + 1) + " of " + root.item.sets : "set"
                        }
                        Grid {
                            x: board.short_ ? restRing.width + Theme.l : Math.round((parent.width - width) / 2)
                            y: board.short_ ? Math.round((parent.height - height) / 2) : restRing.height + Theme.m
                            columns: board.short_ ? 2 : 3
                            spacing: Theme.s
                            verticalItemAlignment: Grid.AlignVCenter
                            Btn { text: "−15 s"; enabled: root.restLeft > 0; onClicked: SessionVM.restAdjust(-15) }
                            Btn { text: "+15 s"; enabled: root.restLeft > 0; onClicked: SessionVM.restAdjust(15) }
                            Btn { kind: "text"; text: "Skip rest"; enabled: root.restLeft > 0; onClicked: SessionVM.restSkip() }
                        }
                        }
                    }
                    Item { id: restSlot; visible: root.isHold && root.v.restEndsMs > 0; width: parent.width; height: childrenRect.height }
                    Item { id: tableSlot; width: parent.width; height: childrenRect.height }
                }
            }
            Column {
                id: doBottom
                anchors { left: parent.left; right: parent.right; top: doFlick.bottom; topMargin: Theme.m }
                spacing: Theme.s
                Item { id: primarySlot; width: parent.width; height: childrenRect.height }
                Item { id: navSlot; width: parent.width; height: childrenRect.height }
            }
        }
    }
}
