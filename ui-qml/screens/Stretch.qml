import QtQuick

// ST-1 stretch player + ST-2 done and reach test (F24).
//   Nav.open("Stretch", {routine: "morning"})     morning | addons | cooldown
// The timing lives in StretchVM (stored end times, G10); this screen shows it.
AppScreen {
    id: root
    property string routine: "morning"
    readonly property bool done: StretchVM.phase === "done"
    readonly property var cur: StretchVM.stretch
    readonly property bool repBased: StretchVM.phase === "reps"

    title: StretchVM.title
    closeIcon: true
    backAction: () => root.leave(StretchVM.stop())
    actions: Txt {
        kind: "label"; muted: true
        text: (root.done ? StretchVM.count : StretchVM.index + 1) + " of " + StretchVM.count
    }

    function leave(message) {
        App.keepScreenOn(false)
        Nav.shell.popScreen()
        if (message !== "") Nav.snack(message)
    }

    Component.onCompleted: {
        if (!StretchVM.active || StretchVM.routineId !== routine) {
            if (!StretchVM.start(routine)) { Nav.shell.popScreen(); Nav.snack("No stretches in this routine"); return }
        }
        App.keepScreenOn(true)                       // G9
    }
    Connections {
        target: StretchVM
        function onCue() { App.beep(); App.haptic() }   // the sound and vibration switches apply (G17)
    }

    // ---------------------------------------------------------- ST-1 ----
    Bar {
        visible: !root.done
        value: StretchVM.count > 0 ? StretchVM.index / StretchVM.count : 0
    }
    Card {
        visible: !root.done
        HowImage {
            visible: (root.cur.picture || "") !== ""
            stretchKey: root.cur.picture || ""
            fallbackText: root.cur.name || ""
        }
        Item {
            width: parent.width; height: Math.max(area.implicitHeight, tight.height)
            Txt { id: area; kind: "over"; text: root.cur.area || ""; anchors.verticalCenter: parent.verticalCenter }
            Badge { id: tight; visible: root.cur.tight === true; kind: "new"; text: "TIGHT SPOT"; anchors.right: parent.right }
        }
        Txt { width: parent.width; kind: "title"; text: root.cur.name || "" }
        Txt { width: parent.width; muted: true; text: root.cur.how || "" }
        Txt { width: parent.width; kind: "label"; color: Theme.statusBelow; text: root.cur.cue || ""; visible: text !== "" }
    }
    Card {
        visible: !root.done
        RingTimer {
            visible: !root.repBased
            anchors.horizontalCenter: parent.horizontalCenter
            progress: StretchVM.progress
            text: StretchVM.bigText
            caption: StretchVM.paused ? "Paused" : ""
            ringColor: StretchVM.phase === "hold" ? Theme.primary : Theme.outline
        }
        Item { visible: root.repBased; width: 1; height: Theme.l }
        Txt {
            visible: root.repBased
            width: parent.width; kind: "number"; horizontalAlignment: Text.AlignHCenter
            text: root.cur.reps || ""
        }
        Item { visible: root.repBased; width: 1; height: Theme.l }
        Txt {
            visible: !root.repBased
            width: parent.width; kind: "title"; horizontalAlignment: Text.AlignHCenter
            text: StretchVM.sideLabel
        }
        Txt { width: parent.width; kind: "label"; muted: true; horizontalAlignment: Text.AlignHCenter; text: StretchVM.detail }
        Row {
            visible: !root.repBased
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: Theme.s
            Btn { text: "−15 s"; Accessible.name: "Hold 15 seconds less"; onClicked: root.say(StretchVM.adjust(-15)) }
            Btn { text: "+15 s"; Accessible.name: "Hold 15 seconds more"; onClicked: root.say(StretchVM.adjust(15)) }
            Btn { kind: "text"; text: "Skip ›"; onClicked: StretchVM.skip() }
        }
        Txt {
            width: parent.width; kind: "caption"; muted: true; horizontalAlignment: Text.AlignHCenter
            text: "Mild tension, never pain · beep + buzz to switch sides"
        }
    }
    Txt {
        visible: !root.done && StretchVM.nextName !== ""
        width: parent.width; kind: "label"; muted: true
        text: "Next: " + StretchVM.nextName
    }
    function say(message) { if (message !== "") Nav.snack(message) }

    // ---------------------------------------------------------- ST-2 ----
    Card {
        visible: root.done
        Txt { width: parent.width; kind: "title"; horizontalAlignment: Text.AlignHCenter; text: StretchVM.title + " done" }
        Txt {
            width: parent.width; muted: true; rich: true; horizontalAlignment: Text.AlignHCenter
            text: StretchVM.minutes + " min · " + StretchVM.doneCount + " of " + StretchVM.count + " stretches"
                  + (App.gameOn && StretchVM.doneCount > 0 ? " · <b>+" + StretchVM.xp + " Mobility XP</b>" : "")
        }
    }
    Card {
        visible: root.done && StretchVM.reachOffered
        Item {
            width: parent.width; height: why.height
            Txt { kind: "over"; text: "Weekly reach test"; anchors.verticalCenter: parent.verticalCenter }
            WhyButton {
                id: why
                anchors.right: parent.right
                title: "Why a reach test?"
                lines: ["It is the towel stretch position: one hand over the shoulder, one up the back.",
                        "The gap between your hands is a simple number for shoulder mobility.",
                        "Once a week is enough: mobility changes slowly.",
                        "Lower is better. It shows on Progress → Body."]
                source: "Your plan · daily stretch (ADR-028)"
            }
        }
        Txt {
            width: parent.width; kind: "label"; muted: true
            text: "After the towel stretch: the gap between your hands behind your back. "
                  + (StretchVM.lastRight >= 0 ? "Filled in from last week — adjust if it changed." : "Measure it once; next week it is filled in.")
        }
        Repeater {
            model: [{key: "right", label: "Right hand on top"}, {key: "left", label: "Left hand on top"}]
            Column {
                id: reachRow
                required property var modelData
                readonly property int value: modelData.key === "right" ? StretchVM.reachRight : StretchVM.reachLeft
                readonly property int last: modelData.key === "right" ? StretchVM.lastRight : StretchVM.lastLeft
                width: parent.width
                spacing: Theme.xs
                opacity: StretchVM.reachSkip ? 0.4 : 1
                Txt { width: parent.width; font.weight: Font.DemiBold; text: reachRow.modelData.label }
                Stepper {
                    value: reachRow.value; step: 1; from: 0; to: 40
                    display: reachRow.value === 0 ? "Touching" : reachRow.value + " cm"
                    label: reachRow.last >= 0 ? "last week " + reachRow.last + " cm" : ""
                    Accessible.name: reachRow.modelData.label + ", gap in centimetres"
                    onMoved: v => StretchVM.setReach(reachRow.modelData.key, Math.round(v))
                }
            }
        }
        Btn {
            kind: "text"
            text: StretchVM.reachSkip ? "✓ Skipping this week" : "Skip the test this week"
            onClicked: StretchVM.reachSkip = !StretchVM.reachSkip
        }
    }

    footer: PrimaryButton {
        text: root.done ? "SAVE" : root.repBased ? "DONE  ›"
            : StretchVM.phase === "ready" ? "START" : StretchVM.paused ? "RESUME" : "PAUSE"
        onClicked: {
            if (root.done) root.leave(StretchVM.save())
            else if (root.repBased) StretchVM.doneReps()
            else if (StretchVM.phase === "ready") StretchVM.begin()
            else if (StretchVM.paused) StretchVM.resume()
            else StretchVM.pause()
        }
    }
}
