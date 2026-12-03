import QtQuick

// YU-8 Report a flare-up: pain at any time, so the plans adjust.
// Open with {joint: "Knee"} to pre-pick where.
AppScreen {
    id: root
    title: "Report a flare-up"
    property string joint: ""
    property int sideIndex: 2
    property int level: -1
    property var picked: []                    // red flags
    readonly property var sides: ["Left", "Right", "Both"]
    readonly property bool flagged: picked.length > 0
    readonly property var verdict: App.rev >= 0 ? BodyVM.flareVerdict(joint, level, flagged) : ({})
    readonly property bool canSave: joint !== "" && (level >= 0 || flagged)

    function pickJoint(name) {
        joint = name
        const st = BodyVM.state(name)
        if (st.limited) sideIndex = sides.indexOf(st.side)
    }
    function toggleFlag(f) {
        const next = picked.slice()
        const at = next.indexOf(f)
        if (at >= 0) next.splice(at, 1); else next.push(f)
        picked = next
    }
    Component.onCompleted: if (joint !== "") pickJoint(joint)

    Txt { width: parent.width; kind: "over"; text: "Where?" }
    Flow {
        width: parent.width; spacing: Theme.s
        Repeater {
            model: App.joints()
            Chip {
                required property string modelData
                text: modelData
                checked: root.joint === modelData
                onClicked: root.pickJoint(modelData)
            }
        }
    }
    Segmented { labels: root.sides; index: root.sideIndex; onPicked: i => root.sideIndex = i }

    Txt { width: parent.width; kind: "over"; text: "How bad, right now? 0 = nothing · 10 = worst" }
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
        visible: root.verdict.text !== undefined && root.verdict.text !== ""
        accent: root.verdict.warn ? "alert" : "info"
        Txt { width: parent.width; rich: true; text: root.verdict.text || "" }
    }
    Disclaimer { text: "General guidance, not medical advice. IronLog never diagnoses." }

    footer: PrimaryButton {
        text: "SAVE"
        enabled: root.canSave
        onClicked: {
            BodyVM.reportFlare(root.joint, root.sides[root.sideIndex], Math.max(0, root.level), root.picked)
            Nav.back()
            Nav.snack(root.flagged ? "Saved. Please have it checked." : "Saved. We'll ask again tomorrow morning.")
        }
    }
}
