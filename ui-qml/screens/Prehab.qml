import QtQuick

// CP-5 Prehab block (F28): what the block is, then START → the guided session.
//   Nav.open("Prehab")
AppScreen {
    id: root
    property var block: { App.watch(App.rev); return CoachVM.prehab() }
    title: "Prehab"
    subtitle: block.valid ? block.reason : ""
    backAction: () => Nav.shell.popScreen()
    actions: WhyButton {
        title: "Why prehab?"
        lines: ["10 minutes of control work keeps a weak joint strong.",
                "It is chosen from your body limitations first, then your sport.",
                "Best on rest days or after cardio, " + (root.block.target || 3) + " times a week.",
                "It counts in the weekly plan, not in the quest: skipping it never breaks a streak.",
                "A harder stage comes as an offer after 2 clean weeks."]
        source: "Your plan · prehab blocks (ADR-030)"
    }

    // The guided session belongs to another part of the app; without it the
    // block can still be marked as done.
    function startBlock() {
        const plan = CoachVM.prehabPlan()
        if (typeof SessionVM !== "undefined" && SessionVM && typeof SessionVM.start === "function") {
            SessionVM.start(plan)
            Nav.replace("Session")
        } else {
            Nav.snack("The guided session isn't available yet. Do the block, then mark it as done.")
        }
    }
    function markDone() {
        const message = CoachVM.logPrehabDone()
        Nav.shell.popScreen()
        Nav.snack(message, "Undo", () => App.undo())
    }

    EmptyState {
        visible: !root.block.valid
        text: "No prehab block right now. It appears when you have a body limitation or a sport."
    }
    Card {
        visible: root.block.valid === true
        Txt { width: parent.width; kind: "over"; text: "This week" }
        Txt { width: parent.width; kind: "title"; text: root.block.title || "" }
        Txt { width: parent.width; kind: "label"; muted: true; text: root.block.meta || "" }
        Bar { value: root.block.target > 0 ? root.block.done / root.block.target : 0; kind: "ok" }
        Txt {
            width: parent.width; kind: "caption"; muted: true
            text: root.block.done >= root.block.target ? "All blocks done this week. One more is fine if it feels good."
                                                        : "Best on rest days or after cardio. Not a quest item."
        }
    }
    Card {
        visible: root.block.valid === true
        spacing: 0
        Txt { width: parent.width; kind: "over"; text: "The block" }
        Repeater {
            model: root.block.items || []
            Item {
                id: row
                required property var modelData
                required property int index
                width: parent.width
                height: Math.max(thumb.height, texts.implicitHeight) + 2 * Theme.s
                Rectangle { visible: row.index > 0; width: parent.width; height: 1; color: Theme.surfaceVariant }
                ExerciseThumb { id: thumb; exerciseId: row.modelData.exerciseId; anchors.verticalCenter: parent.verticalCenter }
                Column {
                    id: texts
                    anchors { left: thumb.right; leftMargin: Theme.m; right: dose.left; rightMargin: Theme.s; verticalCenter: parent.verticalCenter }
                    Txt { width: parent.width; kind: "label"; font.weight: Font.DemiBold; text: row.modelData.name }
                    Txt { width: parent.width; kind: "caption"; muted: true; text: row.modelData.why; visible: text !== "" }
                }
                Txt { id: dose; kind: "label"; text: row.modelData.dose; anchors { right: parent.right; verticalCenter: parent.verticalCenter } }
            }
        }
    }
    Disclaimer { visible: root.block.valid === true }

    footer: [
        PrimaryButton { visible: root.block.valid === true; text: "START"; onClicked: root.startBlock() },
        Btn { visible: root.block.valid === true; kind: "text"; fill: true; text: "I did it already · mark as done"; onClicked: root.markDone() }
    ]
}
