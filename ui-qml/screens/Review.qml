import QtQuick

// SS-5 "How was it?": three taps of feedback that steer the next plan.
// Overall and Energy are pre-picked from the session (shown as suggested);
// pain is never pre-picked.
AppScreen {
    id: root
    title: "How was it?"
    showBack: false
    property string sessionId: ""
    readonly property var info: SessionVM.reviewInfo(sessionId)
    property string overall: info.overall
    property string energy: info.energy
    property string joints: info.joints
    backAction: function() { root.leave() }    // hardware back = skip the review

    function leave() {
        if (App.gameOn && typeof GameVM !== "undefined") Nav.replace("Reveal", {sessionId: root.sessionId})
        else Nav.home(0)
    }
    function save() {
        SessionVM.saveReview(sessionId, overall, energy, joints, note.text)
        if (joints === "pain") Nav.replace("PainCheck", {sessionId: sessionId})
        else leave()
    }

    Txt {
        width: parent.width; kind: "label"; muted: true
        text: root.info.minutes + " min · " + root.info.sets + (root.info.sets === 1 ? " set · " : " sets · ")
            + root.info.prs + (root.info.prs === 1 ? " PR" : " PRs")
    }

    Txt { width: parent.width; kind: "over"; text: "Overall" }
    Flow {
        width: parent.width; spacing: Theme.s
        Repeater {
            model: [["rough", "Rough"], ["ok", "OK"], ["good", "Good"], ["great", "Great"]]
            Chip {
                required property var modelData
                text: modelData[1]
                checked: root.overall === modelData[0]
                suggested: root.info.overall === modelData[0]
                onClicked: root.overall = modelData[0]
            }
        }
    }
    Txt {
        width: parent.width; kind: "label"; muted: true
        visible: root.overall === root.info.overall
        text: "suggested: " + root.info.whyOverall
    }

    Txt { width: parent.width; kind: "over"; text: "Energy" }
    Flow {
        width: parent.width; spacing: Theme.s
        Repeater {
            model: [["low", "Low"], ["normal", "Normal"], ["high", "High"]]
            Chip {
                required property var modelData
                text: modelData[1]
                checked: root.energy === modelData[0]
                suggested: root.info.energy === modelData[0]
                onClicked: root.energy = modelData[0]
            }
        }
    }
    Txt {
        width: parent.width; kind: "label"; muted: true
        visible: root.energy === root.info.energy
        text: "suggested: " + root.info.whyEnergy
    }

    Txt { width: parent.width; kind: "over"; text: "Joints" }
    Flow {
        width: parent.width; spacing: Theme.s
        Repeater {
            model: [["fine", "Fine"], ["stiff", "Stiff"], ["pain", "⚠ Pain"]]
            Chip {
                required property var modelData
                text: modelData[1]
                checked: root.joints === modelData[0]
                onClicked: root.joints = modelData[0]
            }
        }
    }
    Txt {
        width: parent.width; kind: "caption"; muted: true
        text: "Pain is never pre-picked. Tap it yourself if something hurt."
    }

    Field {
        id: note
        label: "Note (optional)"
        placeholder: "Type, or tap the 🎤 on your keyboard"
        multiline: true
    }
    Btn {
        kind: "secondary"; fill: true
        text: "Cool-down stretch"
        onClicked: Nav.open("Stretch", {routine: "cooldown"})
    }

    footer: PrimaryButton { text: "SAVE"; onClicked: root.save() }
}
