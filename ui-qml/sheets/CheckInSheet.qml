import QtQuick

// PR-3 Weekly check-in: weight (the body-weight unit) and waist, starting at the
// last check-in's numbers. One check-in per day: saving again changes it.
//   Nav.sheet("CheckInSheet")  ·  Nav.sheet("CheckInSheet", {iso: "2026-11-22"})
Sheet {
    id: root
    property string iso: App.today
    property var start: ({})
    property real weight: 0
    property real waist: 0
    property bool withWaist: true
    title: iso === App.today ? "Weekly check-in" : "Check-in · " + App.dayLabel(iso)

    Component.onCompleted: {
        start = ProgressVM.checkInDefaults(iso)
        weight = start.weight; waist = start.waist
    }
    function save() {
        const ok = ProgressVM.saveCheckIn(root.iso, root.weight, root.withWaist ? root.waist : 0)
        root.close()
        if (ok) Nav.snack("Check-in saved", "Undo", () => App.undo())
        else Nav.snack("That check-in can't be saved: check the numbers.")
        return ok
    }

    Txt { width: parent.width; kind: "caption"; muted: true; text: root.start.hint || "" }
    Stepper {
        value: root.weight; step: 0.5; from: 20; to: 1500
        display: root.weight + " " + App.bodyUnits; label: "Weight"
        onMoved: v => root.weight = Math.round(v * 10) / 10
    }
    Stepper {
        enabled: root.withWaist
        opacity: root.withWaist ? 1 : 0.4
        value: root.waist; step: 0.5; from: 30; to: 400
        display: root.waist + " cm"; label: "Waist, at the navel"
        onMoved: v => root.waist = Math.round(v * 10) / 10
    }
    Item {
        width: parent.width; height: Theme.tap
        Txt { anchors { left: parent.left; right: skip.left; rightMargin: Theme.s; verticalCenter: parent.verticalCenter } text: "Measure my waist too" }
        Toggle { id: skip; anchors { right: parent.right; verticalCenter: parent.verticalCenter } checked: root.withWaist; onToggled: v => root.withWaist = v; Accessible.name: "Measure my waist too" }
    }

    footer: [
        PrimaryButton { text: "SAVE"; onClicked: root.save() },
        Btn {
            kind: "text"; fill: true; text: "Save + add photos"
            onClicked: { const day = root.iso; if (root.save()) Nav.open("PhotoCapture", {iso: day}) }
        }
    ]
}
