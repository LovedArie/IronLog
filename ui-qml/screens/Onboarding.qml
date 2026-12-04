import QtQuick

// First run (ON-1…10): ten short steps, about two minutes. Every answer
// stays in a draft (ProfileVM.draft) until the last step, which saves
// everything in one change. Back and Skip never lose an answer.
//
// Opened by Main on a fresh log, and by Settings → "Replay first run" with
// { replay: true } — then it starts from the current answers and keeps the
// whole history.
AppScreen {
    id: root
    property bool replay: false
    property int step: 1                      // 1 … 10
    property bool editing: false              // came from a summary row; the button says Done
    readonly property var steps: ["welcome", "goal", "days", "places", "body", "sport", "start", "game", "ready", "summary"]
    readonly property string stepName: steps[step - 1]
    readonly property var d: ProfileVM.draft
    readonly property bool ok: { App.watch(d); return ProfileVM.stepOk(stepName) }
    readonly property bool skippable: stepName === "body" || stepName === "sport"

    title: step === 1 ? "Welcome" : "Set up"
    showBack: step > 1 || replay
    closeIcon: step === 1 && replay
    backAction: function() {
        if (editing) { editing = false; step = 10 }
        else if (step > 1) step -= 1
        else if (replay) Nav.back()
    }
    actions: Txt { kind: "label"; muted: true; text: "Step " + root.step + "/10" }
    spacing: Theme.l

    Component.onCompleted: ProfileVM.beginDraft(replay)
    onStepChanged: flickable.contentY = 0

    function next() {
        if (editing) { editing = false; step = 10 }
        else if (step < 10) step += 1
    }
    function edit(name) { editing = true; step = steps.indexOf(name) + 1 }
    function finish(train) {
        ProfileVM.applyDraft()
        Nav.home(0)
        if (train) Nav.open("TrainNow")
        else Nav.snack("All set. Change any answer in You → Settings")
    }
    function inUnit(lb) { return d.units === "kg" ? Math.round(lb * 0.45359237 * 2) / 2 : lb }

    StepDots { width: parent.width; stretch: true; count: 10; index: root.step - 1 }

    Loader {
        width: parent.width
        sourceComponent: [welcome, goal, days, places, body, sport, start, game, ready, summary][root.step - 1]
    }

    footer: [
        PrimaryButton {
            text: root.step === 1 ? "Get started" : root.step === 10 ? "▶  Train now" : root.editing ? "Done" : "Next"
            enabled: root.ok
            onClicked: root.step === 10 ? root.finish(true) : root.next()
        },
        Btn {
            fill: true; kind: "text"
            visible: (root.step === 1 && !root.replay) || root.step === 10 || (root.skippable && !root.editing)
            text: root.step === 1 ? "Look around with sample data" : root.step === 10 ? "Look around first" : "Skip"
            onClicked: {
                if (root.step === 1) { App.loadDemo(); Nav.home(0) }
                else if (root.step === 10) root.finish(false)
                else { ProfileVM.skip(root.stepName); root.next() }
            }
        },
        Btn {
            fill: true; kind: "text"
            visible: root.step === 1 && !root.replay && !SyncVM.signedIn
            text: "I have an account"
            onClicked: Nav.open("SignIn", { firstRun: true })
        }
    ]

    // ---- ON-1 welcome ----
    Component {
        id: welcome
        Column {
            spacing: Theme.m
            Txt { width: parent.width; kind: "display"; text: "IronLog" }
            Txt { width: parent.width; kind: "title"; text: "Plans today's workout around your time, place and body." }
            HowImage { exerciseId: "boxsquat"; fallbackText: "Box squat" }
            // Who the pictures show (ADR-032). Kept as a setting, not in the
            // draft: it changes pictures only, never the plan.
            Item {
                width: parent.width; height: 48
                Txt { anchors.verticalCenter: parent.verticalCenter; kind: "label"; text: "Pictures show a" }
                Segmented {
                    anchors.right: parent.right
                    width: 180
                    labels: ["Man", "Woman"]
                    index: Prefs.picChar === "woman" ? 1 : 0
                    onPicked: i => Prefs.picChar = (i === 1 ? "woman" : "man")
                }
            }
            Repeater {
                model: [["Plans around your day", "Time, place and how today feels"],
                        ["Logs in one tap", "Repeat a set without typing"],
                        ["Knows your joints", "A knee that needs care stays safe"]]
                Card {
                    required property var modelData
                    padding: Theme.m; spacing: 2
                    Txt { width: parent.width; kind: "title"; text: parent.parent.modelData[0] }
                    Txt { width: parent.width; kind: "label"; muted: true; text: parent.parent.modelData[1] }
                }
            }
            // ON-2: an account is optional, and can wait (Settings → Account & sync).
            Card {
                visible: !root.replay
                padding: Theme.m; spacing: Theme.xs
                Txt {
                    width: parent.width; kind: "label"
                    text: SyncVM.signedIn ? "● Signed in as " + SyncVM.username + ". Your log will sync."
                                          : "Use it on your phone and your PC? An account keeps one log on both. You can also do this later."
                }
                Row {
                    visible: !SyncVM.signedIn
                    spacing: Theme.s
                    Btn { kind: "tonal"; text: "Join with an invite"; onClicked: Nav.open("Join", { firstRun: true }) }
                }
            }
            Txt {
                width: parent.width; kind: "caption"; muted: true
                text: "General guidance, not medical advice. Takes about 2 minutes; change anything later in Settings."
            }
        }
    }

    // ---- ON-3 goal ----
    Component {
        id: goal
        Column {
            spacing: Theme.m
            Txt { width: parent.width; kind: "headline"; text: "What's your main goal?" }
            Txt { width: parent.width; kind: "label"; muted: true; text: "It sets your weekly plan. You can change it any time." }
            Repeater {
                model: ProfileVM.goals()
                ChoiceCard {
                    required property var modelData
                    // One pose from a move the plan really holds: what you
                    // will do, not a body to look like.
                    readonly property var pic: ({
                        "badminton":  { how: "stretch-sidelunge", clip: Qt.rect(180, 60, 880, 740) },
                        "lean-upper": { how: "bandrow", clip: Qt.rect(620, 0, 580, 800) },
                        "lean-lower": { how: "stepup",  clip: Qt.rect(120, 60, 365, 740) },
                        "general":    { how: "goblet",  clip: Qt.rect(140, 0, 310, 800) }
                    })[modelData.id]
                    picture: { App.watch(App.rev); return pic ? App.howUrl(pic.how) : "" }
                    pictureClip: pic ? pic.clip : Qt.rect(0, 0, 0, 0)
                    title: modelData.name
                    subtitle: modelData.blurb
                    selected: root.d.goal === modelData.id
                    onClicked: ProfileVM.setDraft("goal", modelData.id)
                }
            }
        }
    }

    // ---- ON-4 units and days ----
    Component {
        id: days
        Column {
            spacing: Theme.m
            Txt { width: parent.width; kind: "headline"; text: "Units and training days" }
            Txt { kind: "over"; muted: true; text: "TRAINING WEIGHTS IN" }
            Segmented {
                width: 200
                labels: ["lb", "kg"]
                index: root.d.units === "kg" ? 1 : 0
                onPicked: i => ProfileVM.setDraft("units", i === 1 ? "kg" : "lb")
            }
            Txt { kind: "over"; muted: true; text: "BODY WEIGHT IN" }
            Segmented {
                width: 200
                labels: ["lb", "kg"]
                index: (root.d.bodyUnits || root.d.units) === "kg" ? 1 : 0
                onPicked: i => ProfileVM.setDraft("bodyUnits", i === 1 ? "kg" : "lb")
            }
            Txt {
                width: parent.width; kind: "label"; muted: true
                text: "They can differ: kg on the scale, lb on the dumbbells."
            }
            Txt { kind: "over"; muted: true; text: "TRAINING DAYS" }
            Flow {
                width: parent.width; spacing: Theme.s
                Repeater {
                    model: ProfileVM.weekdays()
                    Chip {
                        required property int index
                        required property string modelData
                        text: modelData
                        checked: root.d.days.indexOf(index) >= 0
                        onClicked: ProfileVM.toggleDraft("days", index)
                    }
                }
            }
            Txt {
                width: parent.width; kind: "label"; muted: true; rich: true
                text: root.d.days.length === 0 ? "Pick at least one day."
                    : "<b>" + root.d.days.length + " a week.</b> " + (root.d.goal === "badminton"
                        ? "Your goal suggests 3 strength days; the 2 cardio walks fit around them."
                        : "3 a week suggested; 2–5 works.")
            }
        }
    }

    // ---- ON-5 places and kit ----
    Component {
        id: places
        Column {
            spacing: Theme.m
            Txt { width: parent.width; kind: "headline"; text: "Where do you train?" }
            Segmented {
                labels: ["Home", "Gym", "Both"]
                index: Math.max(0, ["home", "gym", "both"].indexOf(root.d.place))
                onPicked: i => ProfileVM.setDraft("place", ["home", "gym", "both"][i])
            }
            Column {
                width: parent.width; spacing: Theme.m
                visible: root.d.place !== "gym"
                Txt { kind: "over"; muted: true; text: "YOUR HOME KIT" }
                Txt { width: parent.width; kind: "label"; muted: true; text: "Pre-filled with a common home kit. Tap to change." }
                Txt { kind: "label"; text: root.d.units === "kg" ? "Dumbbells (kg, about)" : "Dumbbells (lb)" }
                Flow {
                    width: parent.width; spacing: Theme.s
                    Repeater {
                        // the usual weights, plus any weight added below
                        model: {
                            const all = ProfileVM.dumbbellChoices().slice()
                            for (const w of root.d.dumbbells) if (all.indexOf(w) < 0) all.push(w)
                            return all.sort((a, b) => a - b)
                        }
                        Chip {
                            required property var modelData
                            compact: true
                            text: String(root.inUnit(modelData))
                            checked: root.d.dumbbells.indexOf(modelData) >= 0
                            Accessible.name: text + " " + root.d.units
                            onClicked: ProfileVM.toggleDraft("dumbbells", modelData)
                        }
                    }
                }
                AddWeight {
                    units: root.d.units
                    onAdd: lb => {
                        if (root.d.dumbbells.indexOf(lb) >= 0) Nav.snack("That weight is already in the list.")
                        else ProfileVM.toggleDraft("dumbbells", lb)
                    }
                }
                Txt { kind: "label"; text: "Other" }
                Flow {
                    width: parent.width; spacing: Theme.s
                    Repeater {
                        model: ProfileVM.otherItems()
                        Chip {
                            required property string modelData
                            text: modelData
                            checked: root.d.other.indexOf(modelData) >= 0
                            onClicked: ProfileVM.toggleDraft("other", modelData)
                        }
                    }
                }
            }
            Card {
                accent: "info"
                visible: root.d.place !== "home"
                Txt {
                    width: parent.width; kind: "label"
                    text: "Gym: barbell, cables, machines and dumbbells to " + root.inUnit(50) + " " + root.d.units
                        + " are assumed. Heavier dumbbells or less kit? Change it later in Settings → Places."
                }
            }
        }
    }

    // ---- ON-6 joints that need care ----
    Component {
        id: body
        Column {
            spacing: Theme.m
            Txt { width: parent.width; kind: "headline"; text: "Any joint that needs care?" }
            Txt { width: parent.width; kind: "label"; muted: true; text: "Plans stay inside it. You say how it feels; IronLog never diagnoses." }
            Row {
                width: parent.width; spacing: Theme.s
                ChoiceCard { width: (parent.width - Theme.s) / 2; title: "No"; selected: root.d.care === "no"; onClicked: ProfileVM.setDraft("care", "no") }
                ChoiceCard { width: (parent.width - Theme.s) / 2; title: "Yes"; selected: root.d.care === "yes"; onClicked: ProfileVM.setDraft("care", "yes") }
            }
            Column {
                width: parent.width; spacing: Theme.m
                visible: root.d.care === "yes"
                Txt { kind: "over"; muted: true; text: "WHICH JOINT?" }
                Flow {
                    width: parent.width; spacing: Theme.s
                    Repeater {
                        model: App.joints()
                        Chip {
                            required property var modelData
                            readonly property string joint: typeof modelData === "string" ? modelData : modelData.id
                            text: typeof modelData === "string" ? modelData : (modelData.name || modelData.id)
                            checked: root.d.joints.some(j => j.joint === joint)
                            onClicked: ProfileVM.toggleJoint(joint)
                        }
                    }
                }
                Txt { width: parent.width; kind: "label"; muted: true; visible: root.d.joints.length === 0; text: "Pick at least one joint, or choose No." }
                Repeater {
                    model: root.d.joints
                    Card {
                        id: jointCard
                        required property int index
                        required property var modelData
                        Txt { kind: "title"; text: jointCard.modelData.joint }
                        Segmented {
                            labels: ["Left", "Right", "Both"]
                            index: Math.max(0, labels.indexOf(jointCard.modelData.side))
                            onPicked: i => ProfileVM.setJoint(jointCard.index, "side", labels[i])
                        }
                        Txt { kind: "label"; text: "What feels OK now?" }
                        Repeater {
                            model: 4
                            ChoiceCard {
                                required property int index
                                title: "Stage " + (index + 1)
                                subtitle: ProfileVM.feelText(jointCard.modelData.joint, index + 1)
                                selected: jointCard.modelData.stage === index + 1
                                onClicked: ProfileVM.setJoint(jointCard.index, "stage", index + 1)
                            }
                        }
                        Txt {
                            width: parent.width; kind: "caption"; muted: true
                            text: ProfileVM.stageUse(jointCard.modelData.joint, jointCard.modelData.stage)
                        }
                    }
                }
            }
        }
    }

    // ---- ON-7 sport ----
    Component {
        id: sport
        Column {
            spacing: Theme.m
            Txt { width: parent.width; kind: "headline"; text: "A sport to protect?" }
            Txt { width: parent.width; kind: "label"; muted: true; text: "Your sport days come first. Not playing right now? Pick the sport and leave the days empty." }
            Flow {
                width: parent.width; spacing: Theme.s
                Repeater {
                    model: ProfileVM.sports()
                    Chip {
                        required property var modelData
                        text: modelData.name
                        checked: root.d.sport === modelData.id
                        onClicked: ProfileVM.setDraft("sport", modelData.id)
                    }
                }
            }
            Column {
                width: parent.width; spacing: Theme.m
                visible: root.d.sport !== ""
                Txt { kind: "over"; muted: true; text: "USUAL " + ProfileVM.sportName(root.d.sport).toUpperCase() + " DAYS" }
                Flow {
                    width: parent.width; spacing: Theme.s
                    Repeater {
                        model: ProfileVM.weekdays()
                        Chip {
                            required property int index
                            required property string modelData
                            text: modelData
                            checked: root.d.sportDays.indexOf(index) >= 0
                            onClicked: ProfileVM.toggleDraft("sportDays", index)
                        }
                    }
                }
                Txt {
                    width: parent.width; kind: "label"; muted: true; visible: root.d.sportDays.length === 0
                    text: "No days: nothing is planned around play yet, but stretches and prehab still cover what "
                        + ProfileVM.sportName(root.d.sport).toLowerCase() + " loads. Add days in Settings → Sport when you play again."
                }
                Card {
                    accent: "info"
                    visible: root.d.sportDays.length > 0
                    Txt {
                        width: parent.width; kind: "label"; rich: true
                        text: "No hard leg session the day before. <b>Train now → Before my sport</b> gives a moving warm-up; static stretches wait until after play."
                    }
                }
            }
        }
    }

    // ---- ON-8 starting point ----
    Component {
        id: start
        Column {
            spacing: Theme.m
            Txt { width: parent.width; kind: "headline"; text: "When did you last train regularly?" }
            Repeater {
                model: ProfileVM.startChoices()
                ChoiceCard {
                    required property var modelData
                    title: modelData.title
                    subtitle: modelData.subtitle
                    selected: root.d.start === modelData.id
                    onClicked: ProfileVM.setDraft("start", modelData.id)
                }
            }
            Card {
                accent: "info"
                visible: root.d.start !== "" && root.d.start !== "month"
                Txt {
                    width: parent.width; kind: "label"; rich: true
                    text: "<b>Lighter start.</b> Week 1 uses about 60 % of your normal sets, then +10 % a week until full. Your body catches up safely."
                }
            }
        }
    }

    // ---- ON-9 game ----
    Component {
        id: game
        Column {
            spacing: Theme.m
            Txt { width: parent.width; kind: "headline"; text: "Play it like a game?" }
            Txt { width: parent.width; kind: "label"; muted: true; text: "Same plan and log either way. You can switch any time in Settings." }
            Row {
                width: parent.width; spacing: Theme.s
                Repeater {
                    model: [{ id: "on", title: "Game on", sub: "Levels, body map, weekly quests", a: "Legs", b: "Lvl 1", v: 0.4, c: "Quest 1 of 3 ✓", kind: "xp" },
                            { id: "off", title: "Game off", sub: "Plain progress and charts", a: "This week", b: "1 of 3", v: 0.33, c: "Sets per muscle", kind: "primary" }]
                    Rectangle {
                        id: gameCard
                        required property var modelData
                        readonly property bool selected: root.d.game === modelData.id
                        width: (parent.width - Theme.s) / 2
                        height: gameCol.implicitHeight + 2 * Theme.m
                        radius: Theme.radius
                        color: selected ? Theme.tint(Theme.primary, 0.08) : Theme.surface
                        border.width: selected ? 2 : 1
                        border.color: selected ? Theme.primary : Theme.outline
                        Accessible.role: Accessible.Button
                        Accessible.name: modelData.title
                        Column {
                            id: gameCol
                            x: Theme.m; y: Theme.m; width: parent.width - 2 * Theme.m; spacing: Theme.xs
                            Txt { width: parent.width; kind: "title"; text: gameCard.modelData.title + (gameCard.selected ? "  ✓" : "") }
                            Txt { width: parent.width; kind: "label"; muted: true; text: gameCard.modelData.sub }
                            Rectangle {      // a tiny preview of what the screens show
                                width: parent.width; height: previewCol.implicitHeight + 2 * Theme.s
                                radius: Theme.s; color: Theme.surfaceVariant
                                Column {
                                    id: previewCol
                                    x: Theme.s; y: Theme.s; width: parent.width - 2 * Theme.s; spacing: Theme.xs
                                    Item {
                                        width: parent.width; height: previewA.implicitHeight
                                        Txt { id: previewA; kind: "caption"; text: gameCard.modelData.a; font.weight: Font.DemiBold }
                                        Txt { anchors.right: parent.right; kind: "caption"; text: gameCard.modelData.b }
                                    }
                                    Bar { implicitHeight: 8; value: gameCard.modelData.v; kind: gameCard.modelData.kind }
                                    Txt { width: parent.width; kind: "caption"; text: gameCard.modelData.c }
                                }
                            }
                        }
                        MouseArea { anchors.fill: parent; onClicked: ProfileVM.setDraft("game", gameCard.modelData.id) }
                    }
                }
            }
        }
    }

    // ---- readiness note (PAR-Q+ is linked, never copied) ----
    Component {
        id: ready
        Column {
            spacing: Theme.m
            Txt { width: parent.width; kind: "headline"; text: "One health check first" }
            Txt { width: parent.width; kind: "label"; muted: true; text: "It takes two minutes and nothing you answer is stored here." }
            Card {
                accent: "info"
                Txt { width: parent.width; kind: "title"; text: "PAR-Q+ readiness questionnaire" }
                Txt {
                    width: parent.width
                    text: "7 yes/no questions about your heart, joints and health. Any yes? Check with a doctor before you start. You can still continue."
                }
                Btn { kind: "outlined"; text: "Open the PAR-Q+ ›"; onClicked: Qt.openUrlExternally(ProfileVM.parqUrl()) }
                Txt { width: parent.width; kind: "caption"; muted: true; text: "Opens eparmedx.com in your browser." }
            }
            Card {
                Txt { width: parent.width; kind: "title"; text: "While you train" }
                Repeater {
                    model: ["Stop on sharp pain. Soreness the next day is normal; pain in a joint is not.",
                            "IronLog gives general guidance. It is not medical advice and never diagnoses.",
                            "Chest pain, dizziness or trouble breathing: stop and get help."]
                    Row {
                        required property string modelData
                        width: parent.width; spacing: Theme.s
                        Txt { text: "•"; muted: true }
                        Txt { width: parent.width - 20; kind: "label"; text: parent.modelData }
                    }
                }
            }
        }
    }

    // ---- ON-10 summary ----
    Component {
        id: summary
        Column {
            spacing: Theme.m
            Txt { width: parent.width; kind: "headline"; text: root.replay ? "Your plan is ready" : "Your first plan is ready" }
            Txt { width: parent.width; kind: "label"; muted: true; text: "Tap a line to change it." }
            Card {
                padding: Theme.m; spacing: 0
                Repeater {
                    model: { App.watch(root.d); return ProfileVM.summary() }
                    ListRow {
                        required property int index
                        required property var modelData
                        title: modelData.value
                        subtitle: modelData.label
                        chevron: true
                        divider: index > 0
                        onClicked: root.edit(modelData.step)
                    }
                }
            }
            Repeater {
                model: { App.watch(root.d); return ProfileVM.notes() }
                Card {
                    required property string modelData
                    accent: "info"
                    Txt { width: parent.width; kind: "label"; text: parent.parent.modelData }
                }
            }
            Disclaimer {}
        }
    }
}
