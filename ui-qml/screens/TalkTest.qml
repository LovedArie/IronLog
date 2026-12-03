import QtQuick

// CP-3 Talk test: 10 minutes; every 2 minutes "Can you talk, but not sing?".
// The answers move the speed; the result is the easy (zone 2) pace.
//   Nav.open("TalkTest")
AppScreen {
    id: root
    readonly property var st: CardioVM.tick + App.rev >= 0 ? CardioVM.talkState() : ({})
    readonly property var defaults: CardioVM.talkDefaults()
    property real startSpeed: defaults.speedKmh
    property real startIncline: defaults.incline
    readonly property string phase: st.phase
    title: "Talk test"
    subtitle: phase === "idle" ? "10 minutes" : ""
    closeIcon: true
    backAction: () => { CardioVM.talkStop(); Nav.shell.popScreen() }
    Component.onCompleted: App.keepScreenOn(true)
    Component.onDestruction: App.keepScreenOn(false)

    // ---- before the start ----
    Card {
        visible: root.phase === "idle"
        Txt { width: parent.width; kind: "title"; text: "Find your easy pace" }
        Txt { width: parent.width; kind: "label"
              text: "Walk for 10 minutes. Every 2 minutes the app beeps and asks: can you talk, but not sing? Your answers move the speed up or down a little." }
        Txt { width: parent.width; kind: "label"; muted: true
              text: root.defaults.first ? "Set the treadmill to a pace that feels easy. Pick an incline you can keep for the whole walk."
                                        : "The test starts a little under your current pace. Only the speed changes; keep the incline." }
    }
    Card {
        visible: root.phase === "idle"
        Txt { kind: "over"; text: "Start the treadmill at" }
        Stepper {
            value: root.startSpeed; step: root.defaults.speedStep; from: 1; to: 12; editable: false
            display: App.fmtSpeed(root.startSpeed); label: "speed"
            onMoved: v => root.startSpeed = v
        }
        Stepper {
            visible: root.defaults.first
            value: root.startIncline; step: 1; from: 0; to: 15; editable: false
            display: root.startIncline + " %"; label: "incline"
            onMoved: v => root.startIncline = v
        }
        Txt { visible: !root.defaults.first; width: parent.width; kind: "label"; muted: true; text: "Incline: " + root.startIncline + " % (stays)" }
    }

    // ---- walking ----
    Card {
        visible: root.phase === "run"
        Txt { width: parent.width; kind: "display"; horizontalAlignment: Text.AlignHCenter; text: App.fmtTime(Math.floor((root.st.elapsedMs || 0) / 1000)) }
        Txt { width: parent.width; kind: "label"; muted: true; horizontalAlignment: Text.AlignHCenter
              text: "of 10:00 · question " + (root.st.question || 1) + " of " + (root.st.of || 5) }
        Txt { width: parent.width; kind: "over"; horizontalAlignment: Text.AlignHCenter; text: "Treadmill" }
        Txt { width: parent.width; kind: "headline"; horizontalAlignment: Text.AlignHCenter
              text: App.fmtSpeed(root.st.speedKmh || 0) + " · " + (root.st.incline || 0) + " %" }
    }
    Card {
        visible: root.phase === "run" && root.st.asking === true
        accent: "info"
        Accessible.role: Accessible.AlertMessage
        Txt { width: parent.width; kind: "title"; text: "Can you talk, but not sing?" }
        ChoiceCard { title: "Yes, harder"; subtitle: "Easy: I could sing → a little faster"; onClicked: CardioVM.talkAnswer("harder") }
        ChoiceCard { title: "That's it"; subtitle: "Talking works, singing doesn't → keep"; onClicked: CardioVM.talkAnswer("right") }
        ChoiceCard { title: "Too hard"; subtitle: "I can't finish a sentence → a little slower"; onClicked: CardioVM.talkAnswer("hard") }
    }
    Card {
        visible: root.phase === "run" && root.st.asking !== true
        Txt { width: parent.width; kind: "label"; muted: true
              text: "Walk and breathe. The next question comes at " + (root.st.nextAt || "") + ". Only the speed changes; keep the incline." }
    }

    // ---- the result ----
    Card {
        visible: root.phase === "result"
        Txt { width: parent.width; kind: "over"; horizontalAlignment: Text.AlignHCenter; text: "Your easy (zone 2) pace" }
        Txt { width: parent.width; kind: "display"; horizontalAlignment: Text.AlignHCenter; text: App.fmtSpeed(root.st.speedKmh || 0) }
        Txt { width: parent.width; kind: "title"; horizontalAlignment: Text.AlignHCenter; text: "at " + (root.st.incline || 0) + " % incline" }
        Txt { width: parent.width; kind: "label"; muted: true
              text: root.defaults.first ? "You could talk, but not sing. Your program starts with this pace: week 1 begins today."
                                        : "You could talk, but not sing. Your walks use this pace from the next one; you stay in week " + root.st.week + "." }
    }
    Card {
        visible: root.phase === "result"
        spacing: 0
        Repeater {
            model: root.phase === "result" ? root.st.answers.length : 0
            ListRow { required property int index
                      divider: index > 0; title: root.st.answers[index].at; value: root.st.answers[index].text }
        }
    }

    footer: [
        PrimaryButton {
            visible: root.phase !== "run"
            text: root.phase === "idle" ? "▶  START · 10 MIN" : "SAVE PACE"
            onClicked: {
                if (root.phase === "idle") { CardioVM.talkStart(root.startSpeed, root.startIncline); return }
                const text = CardioVM.talkSave()
                Nav.shell.popScreen()
                if (text !== "") Nav.snack(text, "Undo", () => App.undo())
            }
        },
        Btn {
            visible: root.phase !== "idle"
            kind: root.phase === "run" ? "secondary" : "text"; fill: true
            text: root.phase === "run" ? "Stop the test" : "Don't save"
            onClicked: root.goBack()
        }
    ]
}
