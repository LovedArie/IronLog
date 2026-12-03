import QtQuick

// One game notice for Today (TD-3 rows 2, 3 and 5). Only the first that applies shows:
//   1. a pause is running                → End pause
//   2. 3 cramming sessions this week     → Start exams pause · Not now (remembered for the week)
//   3. a skill fades within 3 days       → Why?   (game on only)
// `active` is false when none applies; the card then takes no space.
Card {
    id: root
    property var pause: { App.watch(App.rev); return GameVM.pause() }
    property bool offer: { App.watch(App.rev); return GameVM.pauseOffer() }
    property var fade: { App.watch(App.rev); return App.gameOn ? GameVM.fadingNotice() : ({}) }
    readonly property string mode: pause.active ? "pause" : offer ? "offer" : fade.skill !== undefined ? "fade" : ""
    readonly property bool active: mode !== ""

    visible: active
    height: active ? implicitHeight : 0
    accent: mode === "fade" ? "warn" : "info"

    Txt {
        width: parent.width; kind: "title"
        text: root.mode === "pause" ? "Paused · " + root.pause.label
            : root.mode === "offer" ? "3 cramming days this week"
            : root.mode === "fade" ? (root.fade.days > 0
                ? root.fade.skill + " starts fading in " + root.fade.days + (root.fade.days === 1 ? " day" : " days")
                : root.fade.skill + " is fading")
            : ""
    }
    Txt {
        width: parent.width; kind: "label"; muted: true
        text: root.mode === "pause" ? root.pause.daysLeft + (root.pause.daysLeft === 1 ? " day left" : " days left")
                + " · nothing fades · " + root.pause.questText
            : root.mode === "offer" ? "Exam time? A pause keeps your levels and your streak, and the week's target gets smaller."
            : root.mode === "fade" ? "Train now will add a " + String(root.fade.skill).toLowerCase() + " move. One set is enough to stop it."
            : ""
    }
    Row {
        spacing: Theme.s
        Btn {
            visible: root.mode === "pause"; text: "End pause"
            onClicked: { GameVM.endPause(); Nav.snack("Pause ended", "Undo", () => App.undo()) }
        }
        Btn { visible: root.mode === "offer"; kind: "tonal"; text: "Start exams pause"; onClicked: Nav.sheet("PauseSheet", {reason: "exams"}) }
        Btn { visible: root.mode === "offer"; kind: "text"; text: "Not now"; onClicked: GameVM.dismissPauseOffer() }
        WhyButton {
            visible: root.mode === "fade"
            title: "Why does it fade?"
            lines: ["A body part that gets no work for 14 days slowly loses level: 0.5 % a day.",
                    "It never drops below half of its best, and getting it back is twice as fast.",
                    "One set for that part resets the 14 days.",
                    "Sick, exams or away? Pause on the You tab stops all fading."]
            source: "Game rules v" + GameVM.rulesVersion
        }
    }
}
