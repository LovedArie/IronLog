import QtQuick

// Today's plan (UI spec TN-6, F7): what to do and why each part is there.
// The plan comes from PlanVM (build it first: PlanVM.build() or sameAsLast()).
AppScreen {
    id: root
    property bool fromWizard: false      // ‹ goes back to the questions, answers kept
    // The revs are used (not just read): a bare `App.watch(App.rev);` statement is dropped by the QML compiler.
    readonly property var plan: PlanVM.planRev + App.rev >= 0 ? PlanVM.current() : ({})
    readonly property var items: plan.items || []
    readonly property bool sport: plan.situation === "sport"
    readonly property bool one: plan.situation === "one"     // just one exercise
    readonly property var warmup: plan.warmup || ({ text: "", minutes: 0 })
    // XP preview comes from the game slice; hidden when the game is off.
    readonly property int xp: {
        if (PlanVM.planRev + App.rev < 0) return 0
        return App.gameOn && typeof GameVM !== "undefined" && items.length > 0 ? GameVM.previewXp(plan.items) : 0
    }
    readonly property string contextLine: {
        const where = plan.situation === "cramming" || one
            ? "Nearby: " + ((plan.nearby || []).filter(n => n !== "None").join(", ") || "nothing")
            : plan.place === "gym" ? "Gym" : plan.place === "limited" ? "Limited kit" : "Home"
        const how = { normal: "Normal", cramming: "Cramming", sore: "Sore / tired", sport: "Before my sport", one: "One exercise" }[plan.situation] || ""
        return (sport ? how : where + " · " + how) + (xp > 0 ? " · about +" + xp + " XP" : "")
    }

    // Wide window (DW-4): the plan on the right, the how-to of the picked
    // exercise on the left. The first one is picked by itself.
    panes: items.length > 0
    property int pickedIndex: 0
    readonly property var pickedItem: items.length > 0 ? items[Math.min(pickedIndex, items.length - 1)] : null
    readonly property string pickedId: pickedItem ? (pickedItem.exerciseId || "") : ""

    title: sport ? (plan.title || "Warm-up") : "Today's plan"
    subtitle: sport ? "" : (plan.title || "")
    backAction: () => { if (root.fromWizard) Nav.replace("TrainNow", {resume: true}); else Nav.back() }
    actions: Txt { kind: "label"; muted: true; text: (root.plan.minutes || 0) + " min" }

    function start() {
        if (typeof SessionVM === "undefined") { Nav.snack("The session screen isn't part of this build yet."); return }
        SessionVM.start(root.plan)
        Nav.replace("Session")
    }

    SidePane {
        screen: root
        shown: root.twoPane
        Card {
            Txt { width: parent.width; kind: "title"; text: root.pickedItem ? root.pickedItem.name || "" : "" }
            HowToDetail { visible: root.pickedId !== ""; exerciseId: root.pickedId }
            Txt {
                visible: root.pickedId === ""
                width: parent.width; muted: true
                text: (root.pickedItem && root.pickedItem.cue) || "No how-to for this step."
            }
        }
    }

    Row {
        width: parent.width; spacing: Theme.s
        Txt { width: parent.width - whyTime.width - Theme.s; anchors.verticalCenter: parent.verticalCenter; kind: "label"; muted: true; text: root.contextLine }
        WhyButton {
            id: whyTime
            title: "Why " + (root.plan.minutes || 0) + " minutes?"
            lines: root.sport
                ? ["Raise, Activate, Mobilise, Potentiate — about 3 minutes each.",
                   "It ends near game speed, so the first rally isn't the warm-up.",
                   "Nothing else is planned before play: you want fresh legs."]
                : root.one
                ? ["One exercise, 2 sets and a short warm-up: small enough to start on a day you would otherwise skip.",
                   "It is the movement you trained longest ago, and never an exercise you already did today.",
                   "No increases today. Tap Swap to pick a different exercise.",
                   "It is not counted as one of the week's strength sessions; the sets still count."]
                : ["You said you have " + PlanVM.minutes + " minutes. The plan never goes over.",
                   "A strength set takes about 3 minutes with its rest; a hold takes its time plus a short rest.",
                   "On a short day isolation moves go first, then a set from each exercise.",
                   "The warm-up is never dropped."]
            source: "your answers and the planner rules"
        }
    }

    // Limits: the safety filter ran first.
    Card {
        visible: (root.plan.limits || "") !== ""
        tappable: true
        padding: Theme.m
        onClicked: Nav.open("Limits")
        Row {
            width: parent.width
            Txt { width: parent.width - 20; kind: "label"; rich: true; text: "Inside your limits: <b>" + (root.plan.limits || "") + "</b>" }
            Text { width: 20; horizontalAlignment: Text.AlignRight; anchors.verticalCenter: parent.verticalCenter; text: "›"; font.pixelSize: 22; color: Theme.inkMuted }
        }
    }

    // Swaps (named with the reason) and situation notes.
    Repeater {
        model: root.plan.notes || []
        Card {
            required property string modelData
            accent: "info"; padding: Theme.m
            Txt { width: parent.width; kind: "label"; text: parent.parent.modelData }
        }
    }

    Card {
        visible: root.warmup.minutes > 0
        Row {
            width: parent.width
            Txt { width: parent.width - warmMin.width; kind: "over"; text: "WARM-UP" }
            Txt { id: warmMin; kind: "label"; text: root.warmup.minutes + " min" }
        }
        Row {
            width: parent.width; spacing: Theme.s
            Txt { width: parent.width - whyWarm.width - Theme.s; anchors.verticalCenter: parent.verticalCenter; muted: true; text: root.warmup.text }
            WhyButton {
                id: whyWarm
                title: "Why warm up?"
                lines: ["Warm muscles and joints handle load better, so the first set isn't the warm-up.",
                        "Moving drills only (RAMP): raise your pulse, wake up the muscles, move the joints, then a few fast reps.",
                        root.one ? "For one exercise it is a single easy round of the same move."
                                 : "It is 4–8 minutes and is never dropped, even on a short day."]
                source: "your fitness plan"
            }
        }
    }

    Card {
        visible: root.items.length > 0
        spacing: 0
        Row {
            width: parent.width; bottomPadding: Theme.s
            Txt { width: parent.width - mainMin.width; kind: "over"; text: root.sport ? "WARM-UP · RAMP" : root.plan.kind === "recovery" ? "RECOVERY" : "MAIN" }
            Txt { id: mainMin; kind: "label"; text: (root.plan.mainMinutes || 0) + " min" }
        }
        Repeater {
            model: root.items
            PlanExerciseRow {
                required property var modelData
                required property int index
                item: modelData
                position: index
                divider: index > 0
                pickable: root.twoPane
                selected: root.twoPane && index === Math.min(root.pickedIndex, root.items.length - 1)
                onPicked: root.pickedIndex = index
                onSwapClicked: Nav.sheet("SwapSheet", {index: index, name: modelData.name})
            }
        }
    }

    EmptyState {
        visible: root.items.length === 0
        text: "Nothing fits today: every exercise for this session is outside your limits or needs equipment that isn't here. Try another place, or check your body limitations."
    }

    Card {
        visible: (root.plan.stretchMinutes || 0) > 0
        Row {
            width: parent.width
            Txt { width: parent.width - stretchMin.width; kind: "over"; text: "STRETCH" }
            Txt { id: stretchMin; kind: "label"; text: (root.plan.stretchMinutes || 0) + " min" }
        }
        Txt {
            width: parent.width; muted: true
            text: (root.plan.cooldown || []).length > 0
                ? "Static holds after the session — areas not stretched yet this week:"
                : "Static holds after the session, for what you just trained."
        }
        Flow {
            width: parent.width; spacing: Theme.s
            visible: (root.plan.cooldown || []).length > 0
            Repeater {
                model: root.plan.cooldown || []
                Rectangle {
                    required property string modelData
                    width: chipText.implicitWidth + 2 * Theme.m; height: 32; radius: 16
                    color: "transparent"; border.width: 1; border.color: Theme.outline
                    Txt { id: chipText; anchors.centerIn: parent; kind: "label"; text: parent.modelData }
                }
            }
        }
    }

    Card {
        visible: root.sport
        Txt { kind: "over"; text: "AFTER PLAY" }
        Txt { width: parent.width; muted: true; text: "Static stretches go after the game, not before: wrists, inner thighs, back of the shoulder (add-on stretches)." }
    }

    Disclaimer {}

    footer: PrimaryButton { text: "START SESSION"; enabled: root.items.length > 0; onClicked: root.start() }
}
