import QtQuick

// SS-6 Pain check: pain during one exercise of the session just finished,
// so the plan can step back. Opens after the review when Joints = Pain.
AppScreen {
    id: root
    title: "Pain check"
    property string sessionId: ""
    property string exerciseId: ""             // "" + notSure = not sure
    property bool notSure: false
    property string joint: ""
    property int level: -1
    property var picked: []                    // red flags
    readonly property var info: SessionVM.reviewInfo(sessionId)
    readonly property bool flagged: picked.length > 0
    readonly property var verdict: BodyVM.painVerdict(level, flagged)
    readonly property bool canSave: (exerciseId !== "" || notSure) && joint !== "" && (level >= 0 || flagged)
    backAction: function() { root.leave() }

    // The review is already saved; after this comes the reveal (game on) or Today.
    function leave() {
        if (App.gameOn && typeof GameVM !== "undefined") Nav.replace("Reveal", {sessionId: root.sessionId})
        else Nav.home(0)
    }
    function pickExercise(id) {
        exerciseId = id; notSure = id === ""
        const j = id === "" ? "" : BodyVM.jointOf(id)
        if (j !== "") joint = j
    }
    function toggleFlag(f) {
        const next = picked.slice()
        const at = next.indexOf(f)
        if (at >= 0) next.splice(at, 1); else next.push(f)
        picked = next
    }

    Txt { width: parent.width; kind: "over"; text: "Which exercise?" }
    Flow {
        width: parent.width; spacing: Theme.s
        Repeater {
            model: root.info.exercises || []
            Chip {
                required property var modelData
                text: modelData.name
                checked: root.exerciseId === modelData.id
                onClicked: root.pickExercise(modelData.id)
            }
        }
        Chip { text: "Not sure"; checked: root.notSure; onClicked: root.pickExercise("") }
    }

    Txt { width: parent.width; kind: "over"; text: "Where?" }
    Flow {
        width: parent.width; spacing: Theme.s
        Repeater {
            model: App.joints()
            Chip {
                required property string modelData
                text: modelData
                checked: root.joint === modelData
                onClicked: root.joint = modelData
            }
        }
    }

    Txt { width: parent.width; kind: "over"; text: "How bad, during? 0 = nothing · 10 = worst" }
    PainScale { value: root.level; onPicked: level => root.level = level }

    Txt { width: parent.width; kind: "over"; text: "Any of these?" }
    Flow {
        width: parent.width; spacing: Theme.s
        Repeater {
            model: BodyVM.flags()
            Chip {
                required property string modelData
                text: modelData
                checked: root.picked.indexOf(modelData) >= 0
                onClicked: root.toggleFlag(modelData)
            }
        }
    }
    Card {
        visible: root.verdict.text !== ""
        accent: root.verdict.warn ? "alert" : "info"
        Txt { width: parent.width; rich: true; text: root.verdict.text }
    }
    Disclaimer { text: "General guidance, not medical advice. IronLog never diagnoses." }

    footer: PrimaryButton {
        text: "SAVE"
        enabled: root.canSave
        onClicked: {
            BodyVM.reportSessionPain(root.exerciseId, root.joint, Math.max(0, root.level), root.picked)
            root.leave()
        }
    }
}
