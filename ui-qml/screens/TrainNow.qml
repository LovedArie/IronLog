import QtQuick

// Train now — three quick questions, then the plan (UI spec TN-1 … TN-5, F8).
// The answers live in PlanVM, so ‹ Back keeps them. The last answer is
// outlined so a repeat is one tap.
AppScreen {
    id: root
    property int step: 1
    property bool resume: false          // came back from the plan: keep the answers
    readonly property string situation: PlanVM.situation
    readonly property bool needsBuild: step === 3 && situation !== "normal"
    readonly property string trail: {    // "30 min · Cramming"
        if (step === 1) return ""
        const names = { normal: "Normal", cramming: "Cramming", sore: "Sore / tired", sport: "Before my sport" }
        return PlanVM.minutes + " min" + (step === 3 ? " · " + names[situation] : "")
    }

    title: "Train now"
    backAction: () => root.stepBack()
    actions: Txt { kind: "label"; muted: true; text: "Step " + root.step + "/3" }

    Component.onCompleted: {
        if (resume) step = situation === "sport" ? 2 : 3
        else PlanVM.begin()
    }

    function stepBack() { if (step > 1) step -= 1; else Nav.back() }
    function buildPlan() {
        PlanVM.build()
        Nav.replace("Plan", {fromWizard: true})
    }

    StepDots { count: 3; index: root.step - 1 }
    Txt { kind: "label"; muted: true; text: root.trail; visible: text !== "" }

    // ---- TN-1 time ----
    Column {
        visible: root.step === 1
        width: parent.width; spacing: Theme.l
        Txt { width: parent.width; kind: "headline"; text: "How much time do you have?" }
        Grid {
            id: times
            width: parent.width; columns: 3; spacing: Theme.s
            Repeater {
                model: [15, 20, 30, 45, 60, 90]
                ChoiceCard {
                    required property int modelData
                    width: (times.width - 2 * times.spacing) / 3
                    title: modelData + " min"
                    suggested: modelData === PlanVM.lastMinutes
                    selected: root.resume && modelData === PlanVM.minutes
                    onClicked: { PlanVM.minutes = modelData; root.step = 2 }
                }
            }
        }
        Txt { width: parent.width; kind: "label"; muted: true; text: "Outlined: last time. Tap a time to go on." }
    }

    // ---- TN-2 situation ----
    Column {
        visible: root.step === 2
        width: parent.width; spacing: Theme.m
        Txt { width: parent.width; kind: "headline"; text: "How is today?" }
        Repeater {
            model: {
                if (App.rev < 0) return []
                const list = [
                    { key: "normal", title: "Normal day", sub: "Full plan for your goal" },
                    { key: "cramming", title: "Cramming", sub: "Short, compound-only, no PRs" },
                    { key: "sore", title: "Sore / tired", sub: "Mobility + easy cardio" }]
                if (PlanVM.hasSport())
                    list.push({ key: "sport", title: "Before my sport", sub: PlanVM.sportName() + " warm-up only — no static holds" })
                return list
            }
            ChoiceCard {
                required property var modelData
                title: modelData.title
                subtitle: modelData.sub
                suggested: modelData.key === PlanVM.lastSituation
                selected: root.resume && modelData.key === PlanVM.situation
                onClicked: {
                    PlanVM.situation = modelData.key
                    if (modelData.key === "sport") root.buildPlan()
                    else root.step = 3
                }
            }
        }
    }

    // ---- TN-3 place (normal day) ----
    Column {
        visible: root.step === 3 && root.situation === "normal"
        width: parent.width; spacing: Theme.m
        Txt { width: parent.width; kind: "headline"; text: "Where are you training?" }
        Row {
            id: places
            width: parent.width; spacing: Theme.s
            Repeater {
                model: [{ key: "home", title: "Home" }, { key: "gym", title: "Gym" }]
                ChoiceCard {
                    required property var modelData
                    width: (places.width - places.spacing) / 2
                    height: Math.max(implicitHeight, 96)
                    title: modelData.title
                    subtitle: App.rev >= 0 ? PlanVM.placeSummary(modelData.key) : ""
                    suggested: modelData.key === PlanVM.lastPlace
                    onClicked: { PlanVM.place = modelData.key; root.buildPlan() }
                }
            }
        }
        Txt { kind: "over"; text: "OPTIONS"; topPadding: Theme.s }
        Flow {
            width: parent.width; spacing: Theme.s
            Chip {
                text: "Quiet — no jumps"
                checked: App.rev >= 0 && PlanVM.quietOnly()
                onClicked: PlanVM.setQuietOnly(!checked)
            }
            Chip {
                text: "Small space"
                checked: App.rev >= 0 && PlanVM.smallSpace()
                onClicked: PlanVM.setSmallSpace(!checked)
            }
        }
    }

    // ---- TN-4 what's nearby (cramming) ----
    Column {
        visible: root.step === 3 && root.situation === "cramming"
        width: parent.width; spacing: Theme.m
        Txt { width: parent.width; kind: "headline"; text: "What's nearby?" }
        Txt { width: parent.width; kind: "label"; muted: true; text: "Ticked = last time. Pick any." }
        Flow {
            width: parent.width; spacing: Theme.s
            Repeater {
                model: ["Dumbbells", "Mat", "Bands", "Chair", "Treadmill", "None"]
                Chip {
                    required property string modelData
                    text: modelData
                    checked: PlanVM.nearby.indexOf(modelData) >= 0
                    onClicked: PlanVM.toggleNearby(modelData)
                }
            }
        }
    }

    // ---- TN-5 what feels sore ----
    Column {
        visible: root.step === 3 && root.situation === "sore"
        width: parent.width; spacing: Theme.m
        Txt { width: parent.width; kind: "headline"; text: "What feels sore?" }
        Txt { width: parent.width; kind: "label"; muted: true; text: "Pick any. The recovery plan stays away from these." }
        Flow {
            width: parent.width; spacing: Theme.s
            Repeater {
                model: ["Legs", "Back", "Shoulders", "Arms", "Core", "All over"]
                Chip {
                    required property string modelData
                    text: modelData
                    checked: PlanVM.sore.indexOf(modelData) >= 0
                    onClicked: PlanVM.toggleSore(modelData)
                }
            }
        }
    }

    footer: [
        PrimaryButton { visible: root.needsBuild; text: "BUILD MY PLAN  ›"; onClicked: root.buildPlan() },
        Btn {
            kind: "text"
            text: "‹ " + (root.step === 1 ? "Cancel" : root.step === 2 ? "Time" : "How is today")
            onClicked: root.stepBack()
        }
    ]
}
