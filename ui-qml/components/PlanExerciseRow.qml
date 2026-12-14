import QtQuick

// One exercise of the plan (TN-6): picture · name, sets × reps · weight,
// why, cue · Swap and Why? on the right.
Item {
    id: root
    property var item: ({})              // a Plan item (see PlanVM.build)
    property int position: 0            // 0-based place in the plan
    property bool divider: true
    // Wide window: a click on the row shows its how-to in the side pane.
    property bool pickable: false
    property bool selected: false
    signal picked()
    signal swapClicked()

    readonly property string dose: {
        if (App.rev < 0) return ""   // App.rev: the unit setting can change
        const each = item.kind === "hold"
            ? (item.seconds >= 120 ? Math.round(item.seconds / 60) + " min" : item.seconds + " s")
            : String(item.reps)
        return item.sets + " × " + each + (item.weight > 0 ? " · " + App.fmtWeight(item.weight, item.unit) : "")
    }

    width: parent ? parent.width : 0
    implicitHeight: Math.max(texts.implicitHeight, buttons.implicitHeight, thumb.height) + 2 * Theme.m
    Rectangle { visible: root.divider && !root.selected; width: parent.width; height: 1; color: Theme.surfaceVariant }
    Rectangle {
        visible: root.selected
        anchors { fill: parent; leftMargin: -Theme.s; rightMargin: -Theme.s }
        radius: Theme.s; color: Theme.tint(Theme.primary, 0.14)
    }
    Hit { visible: root.pickable; radius: Theme.s; onClicked: root.picked() }

    ExerciseThumb {
        id: thumb
        y: Theme.m
        pickAction: root.pickable ? () => root.picked() : null
        onActiveFocusChanged: if (activeFocus && root.pickable && Nav.keyboardNav) root.picked()
        exerciseId: root.item.exerciseId || ""
        letter: root.item.letter || (root.item.name || "?").charAt(0)
        Accessible.name: "How to do " + (root.item.name || "")
    }
    Column {
        id: texts
        anchors { left: thumb.right; leftMargin: Theme.m; right: buttons.left; rightMargin: Theme.s; top: parent.top; topMargin: Theme.m }
        spacing: 2
        Flow {
            width: parent.width; spacing: 6
            Txt { width: Math.min(implicitWidth, parent.width); kind: "title"; text: (root.position + 1) + ". " + (root.item.name || "") }
            Badge { visible: root.item.isNew === true; kind: "new"; text: "NEW" }
        }
        Txt { width: parent.width; kind: "number"; text: root.dose }
        Txt { width: parent.width; kind: "caption"; muted: true; text: "why: " + (root.item.why || ""); visible: (root.item.why || "") !== "" }
        Txt { width: parent.width; kind: "caption"; text: "⚑ " + (root.item.cue || ""); visible: (root.item.cue || "") !== "" }
    }
    Column {
        id: buttons
        anchors { right: parent.right; top: parent.top; topMargin: Theme.s }
        spacing: Theme.xs
        Btn {
            visible: root.item.canSwap === true
            anchors.right: parent.right
            text: "Swap"
            Accessible.name: "Swap " + (root.item.name || "")
            onClicked: root.swapClicked()
        }
        WhyButton {
            anchors.right: parent.right
            title: "Why this exercise"
            lines: {
                const out = (root.item.whyLines || []).slice(0, 4)
                if ((root.item.lastText || "") !== "") out.push("Last time: " + root.item.lastText + ".")
                return out
            }
            source: "your plan and your own log"
        }
    }
}
