import QtQuick

// Swap an exercise of the plan (UI spec TN-7). Only alternatives that pass
// the safety filter are listed. Tap → the row changes, snackbar with Undo.
//   Nav.sheet("SwapSheet", {index: 0, name: "Box squat"})
Sheet {
    id: root
    property int index: 0
    property string name: ""
    readonly property var options: PlanVM.planRev >= 0 ? PlanVM.swapOptions(index) : []
    title: "Swap " + name

    // A one-exercise plan offers the other movements too.
    readonly property bool one: PlanVM.planRev >= 0 && PlanVM.current().situation === "one"
    Txt { width: parent.width; kind: "label"; muted: true; text: root.one ? "Same movement first, then the others. Same limits." : "Same movement, same limits." }
    Repeater {
        model: root.options
        ChoiceCard {
            required property var modelData
            title: modelData.name
            subtitle: modelData.reason
            onClicked: {
                const to = modelData.name
                if (PlanVM.swap(root.index, modelData.id))
                    Nav.snack(root.name + " → " + to, "Undo", () => PlanVM.undoSwap())
                root.close()
            }
        }
    }
    Txt {
        visible: root.options.length === 0
        width: parent.width; muted: true
        text: "No other exercise for this movement fits your limits and equipment today."
    }
}
