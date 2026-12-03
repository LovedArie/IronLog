import QtQuick

// The week at a glance (TD-1 card 1, YU-1, YU-3).
//   Game on:  "Weekly quest" · xp bar · chips · streak · rest tokens · reward.
//   Game off: "This week · 2 of 5 planned" in the primary colour, nothing else (ADR-021).
// `active` is false when there is nothing to show (no planned sessions, or a
// sick / injured pause: rest is the plan) — the card then takes no space.
Card {
    id: root
    property var quest: { App.watch(App.rev); return GameVM.quest() }
    property int streakWeeks: { App.watch(App.rev); return GameVM.streak() }
    property int tokenCount: { App.watch(App.rev); return GameVM.tokens() }
    property string rewardText: { App.watch(App.rev); return GameVM.reward() }
    readonly property bool game: App.gameOn
    readonly property bool active: quest.total > 0

    visible: active
    height: active ? implicitHeight : 0
    Component.onCompleted: GameVM.settleTokens()

    Item {
        width: parent.width; height: Math.max(head.implicitHeight, count.implicitHeight)
        Txt { id: head; kind: "over"; text: root.game ? "Weekly quest" : "This week"; anchors.verticalCenter: parent.verticalCenter }
        Txt {
            id: count
            anchors { right: parent.right; verticalCenter: parent.verticalCenter }
            kind: "label"
            text: !root.game ? root.quest.done + " of " + root.quest.total + " planned"
                : root.quest.done + " of " + root.quest.total + " done"
                  + (root.streakWeeks > 0 ? " · streak " + root.streakWeeks + " wk" : "")
        }
    }
    Bar { value: root.quest.progress; kind: root.game ? "xp" : "primary" }
    Flow {
        width: parent.width; spacing: Theme.s
        Repeater {
            model: root.quest.items
            Rectangle {   // status only: not a button
                required property var modelData
                width: label.implicitWidth + 2 * Theme.m; height: 32; radius: 16
                color: modelData.done ? Theme.surfaceVariant : Theme.surface
                border.width: 1; border.color: modelData.done ? Theme.surfaceVariant : Theme.outline
                Accessible.name: modelData.title + (modelData.done ? ", done" : ", to do")
                Text {
                    id: label
                    anchors.centerIn: parent
                    text: (parent.modelData.done ? "✓ " : "○ ") + parent.modelData.title
                    color: Theme.ink; font.pixelSize: 13; font.weight: Font.Medium
                }
            }
        }
    }
    Txt {
        width: parent.width; kind: "caption"; muted: true
        visible: root.quest.pauseReason !== ""
        text: "Paused week: a smaller target, and nothing fades."
    }
    Item {
        visible: root.game
        width: parent.width; height: visible ? Theme.tap : 0
        Btn {
            anchors { left: parent.left; leftMargin: -Theme.s; verticalCenter: parent.verticalCenter }
            kind: "text"
            text: "Rest tokens " + "◆".repeat(root.tokenCount) + "◇".repeat(Math.max(0, GameVM.maxTokens - root.tokenCount))
            Accessible.name: "Rest tokens: " + root.tokenCount + " of " + GameVM.maxTokens
            onClicked: Nav.sheet("WhySheet", {title: "Rest tokens", lines: [
                "Finish a weekly quest and you earn one rest token.",
                "You can hold " + GameVM.maxTokens + ". A token is used by itself when a week is missed, so your streak stays.",
                "Rest days never break a streak. Only a whole missed week without a token does.",
                "Sick, exams or travelling? Use Pause instead: nothing fades and no token is needed."],
                source: "Game rules v" + GameVM.rulesVersion})
        }
        Btn {
            anchors { right: parent.right; rightMargin: -Theme.s; verticalCenter: parent.verticalCenter }
            width: Math.min(implicitWidth, parent.width * 0.55)
            kind: "text"
            text: root.rewardText !== "" ? "Reward: " + root.rewardText + " ✎" : "Add a reward ✎"
            onClicked: Nav.sheet("RewardSheet")
        }
    }
}
