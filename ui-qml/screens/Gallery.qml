import QtQuick

// Developer aid: every shared component on one page.
//   IronLog --demo --init gallery.qml   (a driver that calls Nav.open("Gallery"))
AppScreen {
    id: root
    title: "Components"
    subtitle: "Design system v1"
    actions: Btn { kind: "text"; text: "Sheet"; onClicked: Nav.sheet("WhySheet", {title: "Why 3 sets?", lines: ["About 3 minutes per set, rest included.", "Your time today fits 9 sets."], source: "Your plan"}) }
    property real weight: 20
    Card {
        Txt { kind: "over"; text: "Type" }
        Txt { kind: "number"; text: App.fmtWeight(root.weight) + " × 8" }
        Txt { kind: "title"; text: "Card title" }
        Txt { width: parent.width; text: "Body text wraps over lines when it is long enough to need it." }
        Txt { kind: "caption"; muted: true; text: "Caption · " + App.todayLabel }
    }
    Card {
        accent: "info"
        Stepper { value: root.weight; step: 5; to: 100; display: App.fmtWeight(root.weight); label: "weight"; onMoved: v => root.weight = v }
        Bar { value: 0.6 }
        Bar { value: 0.4; kind: "xp" }
        Bar { value: 0.8; kind: "fade" }
        Row { spacing: Theme.s; StatusBadge { status: "below" } StatusBadge { status: "ok" } StatusBadge { status: "above" } Badge { text: "NEW"; kind: "new" } Badge { text: "PR"; kind: "pr" } Badge { text: "+30 XP"; kind: "xp" } }
    }
    Flow {
        width: parent.width; spacing: Theme.s
        Chip { text: "Normal"; checked: true }
        Chip { text: "Cramming"; suggested: true }
        Chip { text: "7"; compact: true }
        Btn { text: "Outlined" } Btn { text: "Tonal"; kind: "tonal" } Btn { text: "Danger"; kind: "danger" } Btn { text: "Text"; kind: "text" }
        WhyButton { title: "Why?"; lines: ["Because."] }
    }
    Segmented { labels: ["Strength", "Body", "Photos"]; index: 1 }
    ChoiceCard { title: "Home"; subtitle: "Dumbbells 5–25 lb, bench, bands"; selected: true }
    Card {
        ListRow { title: "Units"; value: App.units; chevron: true; divider: false }
        ListRow { title: "Sounds"; subtitle: "Rest over, switch sides"; trailing: Toggle { checked: true } }
        StepDots { count: 4; index: 1 }
        DayDots { days: [{letter: "M", on: true}, {letter: "T", on: true}, {letter: "W", on: false, today: true}, {letter: "T", on: false}] }
    }
    Row {
        width: parent.width; spacing: Theme.m
        ExerciseThumb { exerciseId: "boxsquat" }
        ExerciseThumb { exerciseId: "ramp1"; letter: "R" }
        RingTimer { width: 120; height: 120; progress: 0.4; text: "18" }
        Sparkline { values: [3, 4, 4, 6, 5, 8] }
    }
    Card {
        LineChart { values: [40, 42, 41, 45, 47]; labels: ["28 Sep", "16 Nov"]; unit: "kg" }
        WeekBars { values: [6, 8, 9, 4]; unit: "sets" }
        StatRow { stats: [{value: 12, label: "sets"}, {value: 3, label: "sessions"}, {value: "+120", label: "XP"}] }
    }
    Card { MuscleDiagram { exerciseId: "boxsquat" } ClipView { exerciseId: "plank" } Field { label: "Name"; placeholder: "Type here"; hint: "A hint" } }
    EmptyState { text: "Nothing logged yet."; actionText: "Log something" }
    Disclaimer {}
    footer: PrimaryButton { text: "START SESSION"; onClicked: Nav.snack("Set deleted", "Undo", () => console.log("undo")) }
}
