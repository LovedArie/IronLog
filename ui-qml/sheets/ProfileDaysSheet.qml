import QtQuick

// Settings → Training days: weekday chips, saved on Done.
Sheet {
    id: root
    title: "Training days"
    property var picked: ProfileVM.profile().days.slice()
    function toggle(day) {
        const next = picked.slice()
        const i = next.indexOf(day)
        if (i >= 0) next.splice(i, 1); else next.push(day)
        picked = next.sort((a, b) => a - b)
    }
    Flow {
        width: parent.width; spacing: Theme.s
        Repeater {
            model: ProfileVM.weekdays()
            Chip {
                required property int index
                required property string modelData
                text: modelData
                checked: root.picked.indexOf(index) >= 0
                onClicked: root.toggle(index)
            }
        }
    }
    Txt {
        width: parent.width; kind: "label"; muted: true
        text: root.picked.length === 0 ? "Pick at least one day." : root.picked.length + " a week. 3 is suggested; 2–5 works."
    }
    footer: PrimaryButton {
        text: "Done"
        enabled: root.picked.length > 0
        onClicked: { ProfileVM.setDays(root.picked); root.close() }
    }
}
