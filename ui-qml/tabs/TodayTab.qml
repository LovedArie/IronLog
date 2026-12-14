import QtQuick

// Today (TD-1 game on · TD-2 game off): what to do now, and one thing to know.
// At most three cards: the week, ONE notice, today. The cards come from the
// features that own them; this file only decides the order and which notice wins.
TabPage {
    id: root
    title: "Today"
    subtitle: App.todayLabel + " · " + SyncVM.shortStatus

    property var done: { App.watch(App.rev); return TodayVM.doneToday() }
    property string lastText: { App.watch(App.rev); App.watch(PlanVM.planRev); return PlanVM.lastSummary() }
    readonly property bool sessionRunning: SessionVM.active || CardioVM.active

    // Card 1: the weekly quest (game on) or "This week" (game off). On a wide
    // window it is the side pane, with the last 12 weeks under it (DW-3).
    panes: true
    SidePane {
        screen: root
        shown: quest.active || root.twoPane
        QuestCard { id: quest }
        Card {
            visible: root.twoPane
            Txt { kind: "over"; text: "12 weeks" }
            TrainingHeatMap { weeks: 12 }
            Txt { width: parent.width; kind: "caption"; muted: true; text: "Darker = more kinds of training that day." }
        }
    }

    // Card 2: one notice, by priority (TD-3):
    // morning pain check > pause running > pause offer > "ready for…" offer > fading.
    readonly property string notice: morning.active ? "morning"
        : (pauseCard.mode === "pause" || pauseCard.mode === "offer") ? "pause"
        : offer.active ? "offer"
        : pauseCard.active ? "pause" : ""
    Item {
        width: parent.width; visible: root.notice === "morning"; height: visible ? morning.height : 0
        MorningCheckCard { id: morning; width: parent.width }
    }
    Item {
        width: parent.width; visible: root.notice === "pause"; height: visible ? pauseCard.height : 0
        PauseNotice { id: pauseCard; width: parent.width }
    }
    Item {
        width: parent.width; visible: root.notice === "offer"; height: visible ? offer.height : 0
        OfferCard { id: offer; width: parent.width }
    }

    // Card 3: today — the daily stretch first, then what's done, then prehab.
    Card {
        spacing: 0
        Txt { kind: "over"; text: "Today" }
        StretchCard { framed: false; width: parent.width }
        Repeater {
            model: root.done
            ListRow {
                required property var modelData
                title: "✓ " + modelData.name
                subtitle: modelData.meta
                trailing: Badge {
                    readonly property int xp: App.gameOn && modelData.sessionId !== "" ? GameVM.sessionXp(modelData.sessionId) : 0
                    visible: xp > 0; kind: "xp"; text: "+" + xp + " XP"
                }
            }
        }
        PrehabCard { framed: false; width: parent.width }
        WhyButton {
            title: "Why stretch in the morning?"
            lines: ["A short routine every morning keeps the range you have and slowly adds to it.",
                    "Holds of 30 seconds per side are enough; longer holds add little.",
                    "Doing it at the same time each day is what makes it stick.",
                    "It never costs your streak: a missed morning is just a missed morning."]
            source: "ADR-028 · daily stretch"
        }
    }

    footer: [
        PrimaryButton {
            text: root.sessionRunning ? "BACK TO SESSION" : "▶  TRAIN NOW"
            onClicked: {
                if (SessionVM.active) Nav.open("Session")
                else if (CardioVM.active) Nav.open("CardioSession")
                else Nav.open("TrainNow")
            }
        },
        Btn {
            fill: true; kind: "tonal"
            visible: root.lastText !== "" && !root.sessionRunning
            text: "Same as last time: " + root.lastText
            onClicked: { if (PlanVM.sameAsLast()) Nav.open("Plan") }
        }
    ]
}
