import QtQuick

// CP-2 Goal tests: one test per page, three kinds of input (a timer that
// counts up, steppers, a choice). Nothing is saved until FINISH; ✕ stops
// without saving; every test can be skipped.
//   Nav.open("GoalTests")
AppScreen {
    id: root
    property var plan: []                 // fixed when the screen opens (RulesVM.testPlan())
    property int step: 0                  // index into plan; plan.length = the results page
    property var values: ({})             // recordId → value (the results so far)
    property var later: ({})              // test id → true ("ask me after my next game")
    // the page's own input
    property int side: 0                  // timer: which side is up
    property string timerPhase: "ready"   // ready | timing | result
    property real t0: 0                   // timer: start timestamp (G10)
    property real nowMs: 0
    property var picks: ({})              // stepper: side key → value
    property int choice: -1               // choice: the picked value, -1 = none

    readonly property var test: step < plan.length ? plan[step] : null
    readonly property bool finished: plan.length > 0 && step >= plan.length
    readonly property bool lastTest: step === plan.length - 1
    readonly property string input: test ? test.input : ""
    readonly property int seconds: timerPhase === "timing" ? Math.min(test ? test.maxSeconds : 60, Math.floor((nowMs - t0) / 1000)) : 0

    title: "Goal tests"
    closeIcon: true
    backAction: () => Nav.shell.popScreen()
    actions: Txt { kind: "label"; muted: true; text: root.plan.length === 0 ? "" : root.finished ? "Done" : (root.step + 1) + " of " + root.plan.length }
    Component.onCompleted: { plan = RulesVM.testPlan(); enter() }
    Component.onDestruction: App.keepScreenOn(false)

    // ---- moving through the tests ----
    function enter() {
        side = 0; timerPhase = "ready"; choice = -1
        const t = test
        if (!t) return
        if (t.input === "stepper") {
            const p = {}
            for (const s of t.sides) p[s.key] = s.hasLast ? s.last : 10
            picks = p
        }
    }
    function next() { step += 1; enter() }
    function put(recordId, value) { const v = Object.assign({}, values); v[recordId] = value; values = v }
    function skip(askLater) {
        const v = Object.assign({}, values)
        for (const s of test.sides) delete v[s.recordId]
        values = v
        if (askLater) { const l = Object.assign({}, later); l[test.id] = true; later = l }
        next()
    }
    function startTimer() { t0 = App.nowMs(); nowMs = t0; timerPhase = "timing"; App.keepScreenOn(true) }
    function stopTimer() {
        put(test.sides[side].recordId, seconds)
        App.keepScreenOn(false)
        if (side + 1 < test.sides.length) { side += 1; timerPhase = "ready" }
        else timerPhase = "result"
    }
    function confirm() {
        const t = test
        if (t.input === "stepper") for (const s of t.sides) put(s.recordId, picks[s.key])
        if (t.input === "choice") put(t.sides[0].recordId, choice)
        next()
    }
    function finish() {
        const results = []
        for (const id in values) results.push({recordId: id, value: values[id]})
        const text = RulesVM.saveTests(results)
        Nav.shell.popScreen()
        if (text !== "") Nav.snack(text, "Undo", () => App.undo())
    }
    // ---- the results page ----
    function tested(t) { return t.sides.every(s => root.values[s.recordId] !== undefined) }
    function valuesLine(t) {
        if (!tested(t)) return root.later[t.id] ? "after your next game" : "skipped"
        return t.sides.map(s => RulesVM.valueText(t.id, root.values[s.recordId]) + (s.key !== "" ? " " + s.key : "")).join(" · ")
    }
    function deltaLine(t) {
        if (!tested(t)) return ""
        return t.sides.map(s => RulesVM.delta(s.recordId, root.values[s.recordId])).filter(d => d !== "").join(" · ")
    }
    function passed(t) { return t.passAtLeast > 0 && tested(t) && t.sides.every(s => root.values[s.recordId] >= t.passAtLeast) }

    Timer {
        interval: 250; repeat: true; running: root.timerPhase === "timing"
        onTriggered: {
            root.nowMs = App.nowMs()
            if (root.test && root.seconds >= root.test.maxSeconds) { App.beep(); root.stopTimer() }   // stops by itself
        }
    }

    StepDots { visible: root.plan.length > 0; width: parent.width; stretch: true; count: root.plan.length; index: root.step }

    EmptyState { visible: root.plan.length === 0; text: "No goal test fits your profile yet." }

    // ---- one test ----
    Item {
        visible: root.test !== null
        width: parent.width; height: Math.max(name.implicitHeight, why.height)
        Txt { id: name; anchors { left: parent.left; right: why.left; rightMargin: Theme.s; verticalCenter: parent.verticalCenter }
              kind: "headline"; text: root.test ? root.test.name : "" }
        WhyButton {
            id: why
            anchors { right: parent.right; verticalCenter: parent.verticalCenter }
            title: "Why goal tests?"
            lines: ["A test every 4 weeks turns \"I think it's better\" into a number.",
                    "The same tests each time, so the numbers compare.",
                    "One test is one day: sleep and stress move it a little. Look at the trend."]
            source: "Your plan: re-test every 4 weeks"
        }
    }
    Txt { visible: root.test !== null; width: parent.width; kind: "label"; text: root.test ? root.test.how : "" }
    Txt { visible: root.test !== null && text !== ""; width: parent.width; kind: "label"; muted: true
          text: root.test && root.test.safety !== "" ? "ⓘ " + root.test.safety : "" }

    // timer: counting up, one side after the other
    Card {
        visible: root.input === "timer" && root.timerPhase !== "result"
        id: timerCard
        readonly property var now: root.input === "timer" ? root.test.sides[root.side] : ({label: "", lastText: ""})
        Txt { width: parent.width; kind: "title"; horizontalAlignment: Text.AlignHCenter; text: timerCard.now.label }
        Txt { width: parent.width; kind: "timer"; horizontalAlignment: Text.AlignHCenter; text: App.fmtTime(root.seconds) }
        Txt { width: parent.width; kind: "label"; muted: true; horizontalAlignment: Text.AlignHCenter
              text: "counts up · last time: " + timerCard.now.lastText }
        Repeater {
            model: root.input === "timer" ? root.side : 0
            Txt { required property int index
                  width: parent.width; kind: "label"; horizontalAlignment: Text.AlignHCenter
                  text: root.test.sides[index].label + ": " + RulesVM.valueText(root.test.id, root.values[root.test.sides[index].recordId] || 0) }
        }
    }
    Card {
        visible: root.input === "timer" && root.timerPhase === "result"
        spacing: 0
        Repeater {
            model: root.input === "timer" && root.timerPhase === "result" ? root.test.sides.length : 0
            ListRow {
                required property int index
                readonly property var s: root.test.sides[index]
                divider: index > 0
                title: s.label
                subtitle: "Last time: " + s.lastText
                value: RulesVM.valueText(root.test.id, root.values[s.recordId] || 0) + "   " + RulesVM.delta(s.recordId, root.values[s.recordId] || 0)
            }
        }
    }

    // stepper: a number for each side
    Card {
        visible: root.input === "stepper"
        Repeater {
            model: root.input === "stepper" ? root.test.sides.length : 0
            Column {
                required property int index
                readonly property var s: root.test.sides[index]
                readonly property real v: root.picks[s.key] !== undefined ? root.picks[s.key] : 0
                width: parent.width; spacing: Theme.xs
                Txt { width: parent.width; kind: "label"; font.weight: Font.Bold; text: parent.s.label }
                Stepper {
                    value: parent.v; step: 1; from: 0; to: 80
                    display: RulesVM.valueText(root.test.id, parent.v)
                    onMoved: nv => { const p = Object.assign({}, root.picks); p[parent.s.key] = nv; root.picks = p }
                }
                Txt { width: parent.width; kind: "caption"; muted: true
                      text: "last: " + parent.s.lastText + (root.test.lowerIsBetter ? " · smaller is better" : "") }
            }
        }
    }

    // choice: pick one
    Card {
        visible: root.input === "choice"
        Txt { width: parent.width; kind: "label"; font.weight: Font.Bold; text: "About how many minutes in?" }
        Flow {
            width: parent.width; spacing: Theme.s
            Repeater {
                model: root.input === "choice" ? root.test.choices : []
                Chip { required property int modelData; required property int index
                       compact: true
                       text: modelData + (index === root.test.choices.length - 1 ? "+" : "")
                       checked: root.choice === modelData
                       onClicked: root.choice = modelData }
            }
        }
        Txt { width: parent.width; kind: "caption"; muted: true
              text: root.input === "choice"
                    ? "Last time: " + root.test.sides[0].lastText + (root.test.later !== "" ? ". Not sure? Answer after your next game." : "") : "" }
    }

    // ---- results ----
    Txt { visible: root.finished; width: parent.width; kind: "headline"; text: "Tests done" }
    Txt { visible: root.finished; width: parent.width; kind: "label"; muted: true
          text: "Finish saves them to Progress → Body. Next tests in 4 weeks." }
    Card {
        visible: root.finished
        spacing: 0
        Repeater {
            model: root.finished ? root.plan.length : 0
            ListRow { required property int index
                      readonly property var t: root.plan[index]
                      divider: index > 0
                      title: t.name; subtitle: root.valuesLine(t); value: root.deltaLine(t) }
        }
    }
    Repeater {
        model: root.finished ? root.plan.length : 0
        Card { required property int index
               visible: root.passed(root.plan[index])
               accent: "info"
               Txt { width: parent.width; kind: "label"; text: "✓ " + root.plan[index].passText } }
    }
    Flow {
        visible: root.finished && App.gameOn
        width: parent.width; spacing: Theme.s
        Repeater {
            model: root.finished ? root.plan.length : 0
            Badge { required property int index
                    visible: root.tested(root.plan[index])
                    kind: "xp"; text: "+10 " + root.plan[index].skill + " XP" }
        }
    }
    Txt { visible: root.finished; width: parent.width; kind: "caption"; muted: true
          text: "↑ better · ↓ worse than last time. One test is one day: sleep and stress move it a little." }

    footer: [
        PrimaryButton {
            visible: root.plan.length > 0
            readonly property string sideName: root.input === "timer" && root.timerPhase !== "result"
                                               ? root.test.sides[root.side].label.toUpperCase() : ""
            readonly property string onward: root.lastTest ? "SEE RESULTS ›" : "NEXT TEST ›"
            text: root.finished ? "FINISH"
                : root.input !== "timer" ? onward
                : root.timerPhase === "ready" ? "START · " + sideName
                : root.timerPhase === "timing" ? "STOP · " + sideName : onward
            enabled: root.finished || root.input !== "choice" || root.choice >= 0
            onClicked: {
                if (root.finished) { root.finish(); return }
                if (root.input === "timer") {
                    if (root.timerPhase === "ready") root.startTimer()
                    else if (root.timerPhase === "timing") root.stopTimer()
                    else root.next()
                    return
                }
                root.confirm()
            }
        },
        Btn {
            visible: root.test !== null && !(root.input === "timer" && root.timerPhase !== "ready")
            kind: "text"; fill: true
            text: root.test !== null && root.test.later !== "" ? root.test.later : "Skip this test"
            onClicked: root.skip(root.test.later !== "")
        }
    ]
}
