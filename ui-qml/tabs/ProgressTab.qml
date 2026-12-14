import QtQuick

// PR-1 Strength · PR-2 Body · Photos: the numbers over time.
// One series per chart; status colours (below / on target / above) are
// never used next to XP.
TabPage {
    id: root
    title: "Progress"
    property int section: 0                   // 0 Strength · 1 Body · 2 Photos

    // ---- strength ----
    property var prs: { App.watch(App.rev); return ProgressVM.recentPrs(5) }
    property var trained: { App.watch(App.rev); return ProgressVM.trainedExercises() }
    property string exId: ""
    readonly property string shownId: exId !== "" ? exId : (trained.length > 0 ? trained[0].id : "")
    property var series: { App.watch(App.rev); return ProgressVM.series(root.shownId) }
    property bool moreExercises: false
    property bool allMuscles: false
    property var muscles: { App.watch(App.rev); return ProgressVM.muscleRows(root.allMuscles || root.twoPane) }
    // Wide window (DW-3): the charts on the left, the lists on the right.
    // Photos, and Strength before the first set, stay one column.
    panes: section === 0 ? trained.length > 0 : section === 1
    property var stall: { App.watch(App.rev); return ProgressVM.stall() }
    // ---- body ----
    property var checkIn: { App.watch(App.rev); return ProgressVM.checkInStatus() }
    property var weight: { App.watch(App.rev); return ProgressVM.bodySeries("weight", 6) }
    property var waist: { App.watch(App.rev); return ProgressVM.bodySeries("waist", 6) }
    property var reach: { App.watch(App.rev); return ProgressVM.reachSeries(8) }
    property var tests: { App.watch(App.rev); return ProgressVM.goalTests() }
    property string photoSummary: { App.watch(App.rev); return PhotoVM.summary() }

    Segmented {
        width: root.twoPane ? Math.min(Theme.btnMax, parent.width) : parent.width
        labels: ["Strength", "Body", "Photos"]; index: root.section; onPicked: i => root.section = i
    }

    // ================= Strength =================
    Column {
        width: parent.width; spacing: Theme.m
        visible: root.section === 0

        EmptyState {
            visible: root.trained.length === 0
            text: "No strength sets yet. Your first session starts the charts."
            actionText: "Go to Today"
            onAction: Nav.tab(0)
        }

        SidePane {
            screen: root
            order: 0
            shown: root.section === 0 && root.trained.length > 0
            Card {
                visible: root.trained.length > 0
                spacing: 0
                Txt { width: parent.width; kind: "over"; text: "Recent PRs" }
                Txt {
                    width: parent.width; muted: true; visible: root.prs.length === 0
                    text: "None yet. A PR is a set that beats every earlier day of that exercise."
                }
                Repeater {
                    model: root.prs
                    ListRow {
                        required property var modelData
                        required property int index
                        divider: index > 0
                        title: modelData.name
                        subtitle: modelData.text
                        value: modelData.date
                        chevron: true
                        onClicked: { root.exId = modelData.exerciseId; root.moreExercises = true }
                    }
                }
            }
        }

        Card {
            visible: root.trained.length > 0
            Item {
                width: parent.width; height: Theme.tap
                Txt { anchors { left: parent.left; right: why1.left; rightMargin: Theme.s; verticalCenter: parent.verticalCenter } kind: "title"; text: root.series.title || "" }
                WhyButton {
                    id: why1
                    anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                    title: "Why an estimate?"
                    lines: ["Lifting your true 1-rep max is risky and tiring. The app estimates it from normal sets instead.",
                            "It uses the Epley formula: weight × (1 + reps ÷ 30).",
                            "Each point is your best set of that day. Warm-ups don't count.",
                            "Holds show the longest hold; bodyweight moves show the most reps."]
                    source: "Epley (1985); arc42 §8.13"
                }
            }
            Flow {
                width: parent.width; spacing: Theme.s
                Repeater {
                    model: root.moreExercises ? root.trained : root.trained.slice(0, 3)
                    Chip {
                        required property var modelData
                        text: modelData.name
                        checked: modelData.id === root.shownId
                        onClicked: root.exId = modelData.id
                    }
                }
                Btn {
                    visible: root.trained.length > 3
                    kind: "text"; text: root.moreExercises ? "Fewer" : "All " + root.trained.length
                    onClicked: root.moreExercises = !root.moreExercises
                }
            }
            LineChart {
                visible: root.series.count > 1
                values: root.series.values || []
                labels: root.series.labels || []
                unit: root.series.unit || ""
            }
            Txt { width: parent.width; kind: "label"; visible: root.series.count > 1; text: root.series.changeText || "" }
            Txt {
                width: parent.width; muted: true; visible: !(root.series.count > 1)
                text: root.series.count === 1 ? "One day logged so far. The line starts with the second day."
                                               : "Nothing logged for this exercise yet."
            }
        }

        SidePane {
            screen: root
            order: 1
            shown: root.section === 0 && root.trained.length > 0
            Card {
                visible: root.trained.length > 0
                Item {
                    width: parent.width; height: Theme.tap
                    Column {
                        anchors { left: parent.left; right: why2.left; rightMargin: Theme.s; verticalCenter: parent.verticalCenter }
                        Txt { width: parent.width; kind: "title"; text: "Sets this week" }
                        Txt { width: parent.width; kind: "caption"; muted: true; text: "Targets from your program: " + ProgressVM.programName(); elide: Text.ElideRight; wrapMode: Text.NoWrap }
                    }
                    WhyButton {
                        id: why2
                        anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                        title: "Why count sets?"
                        lines: ["Muscles grow from enough hard sets per week: too few does little, too many is hard to recover from.",
                                "A set counts 1 for the main muscle and ½ for a helper muscle.",
                                "The week runs Monday to Sunday. Warm-up sets don't count.",
                                "The target range comes from your goal program."]
                        source: "Schoenfeld et al. (2017); arc42 §8.13"
                    }
                }
                Txt { width: parent.width; muted: true; visible: root.muscles.length === 0; text: "No sets logged this week yet." }
                Repeater {
                    model: root.muscles
                    Item {
                        id: mrow
                        required property var modelData
                        width: parent.width; height: 44
                        Accessible.role: Accessible.StaticText
                        Accessible.name: modelData.name + ": " + modelData.text + " sets, target " + modelData.target + ", " + badge.text
                        Column {
                            id: mname
                            anchors { left: parent.left; verticalCenter: parent.verticalCenter }
                            width: 104
                            Txt { width: parent.width; kind: "label"; text: mrow.modelData.name; elide: Text.ElideRight; wrapMode: Text.NoWrap }
                            Txt { width: parent.width; kind: "caption"; muted: true; text: mrow.modelData.text + " of " + mrow.modelData.target }
                        }
                        Bar {
                            anchors { left: mname.right; leftMargin: Theme.s; right: badge.left; rightMargin: Theme.s; verticalCenter: parent.verticalCenter }
                            width: undefined
                            value: mrow.modelData.fill
                            kind: mrow.modelData.status === "ok" ? "ok" : mrow.modelData.status
                        }
                        StatusBadge { id: badge; anchors { right: parent.right; verticalCenter: parent.verticalCenter } width: 82; status: mrow.modelData.status }
                    }
                }
                Btn {
                    visible: !root.twoPane               // the side pane shows them all
                    kind: "text"
                    text: root.allMuscles ? "Show only this week's muscles" : "Show all muscles"
                    onClicked: root.allMuscles = !root.allMuscles
                }
            }
        }

        Card {
            visible: !!root.stall.exerciseId
            accent: "warn"
            Txt { width: parent.width; kind: "title"; text: "Stalled" }
            Txt { width: parent.width; text: root.stall.text || "" }
            Row {
                spacing: Theme.s
                Btn { text: "See the chart"; onClicked: { root.exId = root.stall.exerciseId; root.moreExercises = true } }
                WhyButton {
                    title: "Why a lighter week?"
                    lines: ["When the best set of an exercise stops going up for 3 sessions, tiredness is the usual cause.",
                            "A week with about half the sets lets it clear, and progress often returns.",
                            "Sleep, food and stress count too: a stall is information, not a failure."]
                    source: "Backlog F26"
                }
            }
        }
    }

    // ================= Body =================
    Column {
        width: parent.width; spacing: Theme.m
        visible: root.section === 1

        SidePane {
            screen: root
            order: 0
            shown: root.section === 1
            Card {
                Txt { width: parent.width; kind: "title"; text: "Weekly check-in" }
                Txt { width: parent.width; muted: true; text: root.checkIn.text + (root.checkIn.last ? " · last: " + root.checkIn.last : "") }
                Btn {
                    kind: root.checkIn.due ? "tonal" : "outlined"
                    text: root.checkIn.due ? "Log weight + waist" : "Change this week's check-in"
                    onClicked: Nav.sheet("CheckInSheet", {})
                }
            }
        }

        Repeater {
            model: [{name: "Weight", data: root.weight}, {name: "Waist", data: root.waist}]
            Card {
                id: bodyCard
                required property var modelData
                Txt {
                    width: parent.width; kind: "title"
                    text: bodyCard.modelData.name + " · 6 weeks" + (bodyCard.modelData.data.changeText ? " (" + bodyCard.modelData.data.changeText + ")" : "")
                }
                LineChart {
                    visible: bodyCard.modelData.data.count > 1
                    values: bodyCard.modelData.data.values
                    labels: bodyCard.modelData.data.labels
                    unit: bodyCard.modelData.data.unit
                    lowerIsBetter: false; showBest: false
                    chartHeight: 120
                }
                Txt {
                    width: parent.width; kind: "label"; visible: !!bodyCard.modelData.data.trendText
                    text: "Trend: " + bodyCard.modelData.data.trendText
                }
                Txt {
                    width: parent.width; muted: true; visible: !(bodyCard.modelData.data.count > 1)
                    text: bodyCard.modelData.data.count === 1 ? "One check-in so far. The line starts with the second."
                                                               : "No check-ins in the last 6 weeks."
                }
            }
        }

        Card {
            Txt { width: parent.width; kind: "title"; text: "Behind-the-back reach · 8 weeks" }
            Txt { width: parent.width; kind: "caption"; muted: true; text: "The gap between your hands in cm: lower = better. Chart: left hand on top." }
            LineChart {
                visible: root.reach.count > 1
                values: root.reach.values; labels: root.reach.labels
                unit: "cm"; lowerIsBetter: true; chartHeight: 120; decimals: 0
            }
            Repeater {
                model: root.reach.sides
                ListRow {
                    required property var modelData
                    title: modelData.name
                    value: modelData.text + " · " + modelData.change
                }
            }
            Txt {
                width: parent.width; muted: true; visible: root.reach.sides.length === 0
                text: "No reach test yet. It is part of the Sunday morning stretch."
            }
        }

        SidePane {
            screen: root
            order: 1
            shown: root.section === 1
            Card {
                spacing: 0
                Txt { width: parent.width; kind: "title"; text: "Goal tests · every 4 weeks" }
                Txt { width: parent.width; muted: true; text: root.tests.dueText.charAt(0).toUpperCase() + root.tests.dueText.slice(1) }
                Repeater {
                    model: root.tests.rows
                    ListRow {
                        required property var modelData
                        title: modelData.title
                        subtitle: modelData.date
                        value: modelData.text
                    }
                }
                Btn { kind: "text"; text: "Goal tests ›"; onClicked: Nav.open("GoalTests") }
            }

            Card {
                padding: Theme.m
                ListRow {
                    divider: false
                    title: "Progress photos"; value: root.photoSummary; chevron: true
                    onClicked: Nav.open("Photos", {})
                }
            }
        }

    }

    // ================= Photos =================
    Column {
        width: parent.width; spacing: Theme.m
        visible: root.section === 2
        Card {
            Txt { width: parent.width; kind: "title"; text: "Progress photos" }
            Txt { width: parent.width; muted: true; text: root.photoSummary.charAt(0).toUpperCase() + root.photoSummary.slice(1) }
            Txt {
                width: parent.width
                text: "Front, side and back, once a week. Photos stay on this device and are never in the CSV export. They open behind a cover so nobody sees them over your shoulder."
            }
            Btn { kind: "tonal"; text: "Open photos"; onClicked: Nav.open("Photos", {}) }
        }
    }
}
