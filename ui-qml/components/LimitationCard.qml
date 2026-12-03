import QtQuick

// One joint on the Body limitations screen (YU-7): side, stage, what the
// stage allows, and the way to report a flare-up. `lim` is one entry of
// BodyVM.limitations().
Card {
    id: root
    property var lim: ({})
    property bool showLog: false
    readonly property string joint: lim.joint || ""
    readonly property var log: App.rev >= 0 && root.showLog ? BodyVM.painLog(root.joint) : []

    Item {
        width: parent.width; height: Theme.tap
        Txt { anchors { left: parent.left; verticalCenter: parent.verticalCenter }
                kind: "title"; text: root.joint }
        Btn {
            anchors { right: parent.right; verticalCenter: parent.verticalCenter }
            kind: "text"; text: "Remove"
            Accessible.name: "Remove " + root.joint
            onClicked: {
                const name = root.joint
                BodyVM.remove(name)
                Nav.snack(name + " removed", "Undo", function() { App.undo() })
            }
        }
    }
    Segmented {
        labels: ["Left", "Right", "Both"]
        index: root.lim.sideIndex === undefined ? 2 : root.lim.sideIndex
        onPicked: i => BodyVM.setSide(root.joint, labels[i])
    }
    Stepper {
        value: root.lim.stage || 1
        from: 1; to: 4; step: 1
        editable: false
        display: "Stage " + value
        label: "1 = most careful · 4 = everything"
        onMoved: v => BodyVM.setStage(root.joint, v)
    }
    Txt { width: parent.width; kind: "label"; muted: true; text: root.lim.ladder || "" }
    Txt {
        width: parent.width; kind: "label"
        font.weight: Font.DemiBold
        text: root.lim.loweredText || ""
        visible: text !== ""
    }
    Txt { width: parent.width; kind: "caption"; muted: true; text: root.lim.unlocks || ""; visible: text !== "" }
    Row {
        spacing: Theme.s
        Btn { kind: "text"; text: "Report a flare-up"; onClicked: Nav.open("FlareUp", {joint: root.joint}) }
        Btn { kind: "text"; text: root.showLog ? "Hide pain log" : "Pain log"; onClicked: root.showLog = !root.showLog }
    }
    Column {
        visible: root.showLog
        width: parent.width; spacing: Theme.s
        Txt { width: parent.width; kind: "over"; text: "This week overall, 0–10" }
        PainScale {
            onPicked: level => { BodyVM.rateWeek(root.joint, level); value = -1; Nav.snack("Weekly rating saved: " + level + "/10") }
        }
        Txt { width: parent.width; kind: "label"; muted: true; text: "Nothing in the pain log yet."; visible: root.log.length === 0 }
        Repeater {
            model: root.log.slice(-6).reverse()
            Txt {
                required property var modelData
                width: parent.width; kind: "label"
                text: modelData.label + " · " + modelData.kind
                    + (modelData.kind === "red flag cleared" ? "" : " · " + modelData.level + "/10")
                    + (modelData.exercise !== "" ? " · " + modelData.exercise : "")
                    + (modelData.flags.length > 0 ? " · " + modelData.flags.join(", ") : "")
            }
        }
    }
}
