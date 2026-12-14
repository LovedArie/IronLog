import QtQuick

// You (YU-1 game on · YU-3 game off): the character sheet, or plain progress.
// Everything shown is derived from the log (ADR-014).
TabPage {
    id: root
    title: "You"
    readonly property bool game: App.gameOn
    property var sheet: { App.watch(App.rev); return GameVM.sheet() }
    property var pause: { App.watch(App.rev); return GameVM.pause() }
    property var programs: { App.watch(App.rev); return GameVM.programsCard() }
    property var unlocks: { App.watch(App.rev); return GameVM.unlocks() }
    property bool showAll: false
    // Wide window (DW-3). Game on: the body map on the left; quest, skills,
    // programs and unlocks on the right. Game off: programs and the week on
    // the left, the calendar on the right.
    panes: true

    // Skills for the list: fading first, then the highest level.
    readonly property var ranked: {
        const all = (sheet.skills || []).slice()
        if (showAll || twoPane) return all      // the side pane has room for all of them
        const soon = s => (s.fading || s.fadesInDays > 0) ? 1 : 0
        all.sort((a, b) => soon(b) - soon(a) || b.level - a.level || b.progress - a.progress)
        return all.slice(0, 3)
    }
    function skillNamed(name) { return (sheet.skills || []).find(s => s.name === name) || {level: 1, progress: 0} }
    function openSkill(name) { Nav.sheet("SkillSheet", {skill: name}) }

    Component.onCompleted: {
        GameVM.settleTokens()
        if (GameVM.rulesChanged() && game) Nav.snack("Game rules updated — levels recalculated")
    }

    actions: [
        Btn { visible: root.game; text: root.pause.active ? "Paused" : "Pause"; onClicked: Nav.sheet("PauseSheet") },
        Btn { width: Theme.tap; fontSize: 20; text: "⚙"; Accessible.name: "Settings"; onClicked: Nav.open("Settings") }
    ]

    // ---- game on: level, body map, quest, skills ----
    Item {
        visible: root.game
        width: parent.width; height: visible ? Theme.tap : 0
        Txt { anchors.verticalCenter: parent.verticalCenter; kind: "title"; text: "Total level " + (root.sheet.totalLevel || 0) }
        Btn {
            anchors { right: parent.right; verticalCenter: parent.verticalCenter }
            text: "How XP works"
            onClicked: Nav.sheet("WhySheet", {title: "How XP works", lines: [
                "Every set gives 10 XP to the body part it trains, and 5 to each part that helps.",
                "A personal record adds 25. Cardio and stretching give XP per minute to Stamina and Mobility.",
                "Pain never earns XP. Stopping because it hurts is always the right call.",
                "14 days without work and a part slowly fades — never below half, and it comes back twice as fast.",
                "Levels are worked out from your log, so nothing is ever lost. Pause stops all fading."],
                source: "Game rules v" + GameVM.rulesVersion})
        }
    }
    Card {
        visible: root.game
        BodyMap {
            // The map never grows past 480 dp tall (UI spec DW-3).
            width: Math.min(parent.width, Math.round(480 * vbW / vbH))
            anchors.horizontalCenter: parent.horizontalCenter
            onPicked: skill => root.openSkill(skill)
        }
        Repeater {
            model: ["Stamina", "Mobility"]
            Item {
                id: extra
                required property string modelData
                readonly property var s: root.skillNamed(modelData)
                readonly property bool soon: s.fading === true || s.fadesInDays > 0
                width: parent.width; height: Theme.tap
                Accessible.role: Accessible.Button
                Accessible.name: modelData + ", level " + s.level
                Txt { id: eName; width: 80; anchors.verticalCenter: parent.verticalCenter; text: extra.modelData }
                Txt { id: eLevel; width: 32; anchors { left: eName.right; verticalCenter: parent.verticalCenter } kind: "label"; text: "L" + extra.s.level }
                Bar {
                    anchors { left: eLevel.right; right: parent.right; verticalCenter: parent.verticalCenter }
                    value: extra.s.progress; kind: extra.soon ? "fade" : "xp"
                }
                Hit { radius: Theme.s; onClicked: root.openSkill(extra.modelData) }
            }
        }
        Txt {
            width: parent.width; kind: "caption"; muted: true
            text: "Darker = higher level · stripes = fading soon · red number = recent pain (0–10). Tap a part for its detail."
        }
    }

    // ---- programs (game off: first) ----
    Loader { width: parent.width; active: !root.game; visible: active; sourceComponent: programsCard }

    // Game off: "This week" stays in the column, under the programs.
    QuestCard { visible: active && !root.game; height: visible ? implicitHeight : 0 }
    SidePane { screen: root; shown: root.game && quest.active; QuestCard { id: quest } }

    SidePane {
    screen: root
    order: 1
    Card {
        visible: root.game
        Item {
            width: parent.width; height: 20
            Txt { kind: "over"; text: "Skills"; anchors.verticalCenter: parent.verticalCenter }
            Txt { anchors { right: parent.right; verticalCenter: parent.verticalCenter } kind: "caption"; muted: true; text: "to next level" }
        }
        Repeater {
            model: root.ranked
            Item {
                id: row
                required property var modelData
                readonly property bool soon: modelData.fading === true || modelData.fadesInDays > 0
                width: parent.width; height: Theme.tap
                Accessible.role: Accessible.Button
                Accessible.name: modelData.name + ", level " + modelData.level
                Txt { id: sName; width: 88; anchors.verticalCenter: parent.verticalCenter; text: row.modelData.name }
                Txt { id: sLevel; width: 32; anchors { left: sName.right; verticalCenter: parent.verticalCenter } kind: "label"; text: "L" + row.modelData.level }
                Bar {
                    anchors { left: sLevel.right; right: sNext.left; rightMargin: Theme.s; verticalCenter: parent.verticalCenter }
                    value: row.modelData.progress; kind: row.soon ? "fade" : "xp"
                }
                Txt {
                    id: sNext
                    width: 76; anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                    kind: "label"; horizontalAlignment: Text.AlignRight
                    text: (row.soon ? "fading" : row.modelData.toNext + (row.modelData.unit === "minutes" ? " min" : " sets"))
                        + (row.modelData.comeback ? " ×2" : "")
                }
                Hit { radius: Theme.s; onClicked: root.openSkill(row.modelData.name) }
            }
        }
        Btn {
            visible: !root.twoPane
            x: -Theme.s
            kind: "text"; text: root.showAll ? "Show top 3" : "Show all 8 skills"
            onClicked: root.showAll = !root.showAll
        }
    }

    Loader { width: parent.width; active: root.game; visible: active; sourceComponent: programsCard }

    // ---- game off: the calendar ----
    Card {
        visible: !root.game
        Txt { kind: "over"; text: "Training calendar · 12 weeks" }
        TrainingHeatMap { weeks: 12 }
        Txt { width: parent.width; kind: "caption"; muted: true; text: "Darker = more kinds of training that day." }
    }

    // ---- unlocks ----
    Card {
        visible: root.unlocks.length > 0
        ListRow {
            divider: false; chevron: true
            title: root.game ? "Unlocks (" + root.unlocks.length + ")" : "New exercises available"
            subtitle: root.unlocks.slice(0, 3).map(u => u.name).join(" · ")
            onClicked: Nav.sheet("WhySheet", {title: root.game ? "Unlocks" : "New exercises",
                lines: root.unlocks.map(u => u.name + " — " + u.reason)
                    .concat(["They can now show up in your plans and as swaps."]),
                source: "Your body limitations"})
        }
    }

    // ---- game off: pauses are still there, with plain words ----
    Card {
        visible: !root.game
        ListRow {
            divider: false; chevron: true
            title: "Lighter weeks"
            subtitle: "Exams, sick, injured, travel" + (root.pause.active ? " — now: " + root.pause.label : "")
            onClicked: Nav.sheet("PauseSheet")
        }
    }
    }   // SidePane

    Component {
        id: programsCard
        Card {
            Txt { kind: "over"; text: "Programs" }
            ListRow {
                divider: false; chevron: true
                title: root.programs.goal.name; subtitle: root.programs.goal.sub
                onClicked: Nav.sheet("ProgramPickerSheet")
            }
            ListRow {
                chevron: true
                title: root.programs.cardio.title; subtitle: root.programs.cardio.sub
                onClicked: Nav.open("CardioProgram")
            }
            ListRow {
                chevron: true
                title: root.programs.sport.title; subtitle: root.programs.sport.sub
                onClicked: Nav.open("Sport")
            }
            ListRow {
                visible: root.programs.prehab.show
                chevron: true
                title: root.programs.prehab.title; subtitle: root.programs.prehab.sub
                onClicked: Nav.sheet("WhySheet", {title: "Why prehab?", lines: [
                    "Short, easy work for the muscles that hold a joint steady.",
                    "Three times a week is enough; it sits on Today until it is done.",
                    "It follows the stage you set for the joint, and moves on only when it stays pain-free."],
                    source: "Your body limitations"})
            }
            ListRow {
                chevron: true
                title: "Goal tests"; subtitle: "Reach, balance and time before gassed"
                onClicked: Nav.open("GoalTests")
            }
            ListRow {
                chevron: true
                title: "Body limitations"; subtitle: root.programs.limits.sub
                onClicked: Nav.open("Limits")
            }
        }
    }
}
