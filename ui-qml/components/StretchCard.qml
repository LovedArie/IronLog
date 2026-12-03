import QtQuick

// The stretch part of Today's card 3 (TD-1, F24): the last 7 mornings as
// dots, then one row per routine that isn't done today, each with [Start].
//   StretchCard { }                     its own card
//   StretchCard { framed: false }       rows only, inside another Card
// `active` is false when both routines are done today: the card then takes
// no room (height 0, invisible).
Card {
    id: root
    property bool framed: true
    property var morning: { App.watch(App.rev); return StretchVM.routine("morning") }
    property var addons: { App.watch(App.rev); return StretchVM.routine("addons") }
    property var week: { App.watch(App.rev); return StretchVM.week() }
    readonly property bool active: (morning.count > 0 && !morning.doneToday) || (addons.count > 0 && !addons.doneToday)

    visible: active
    height: active ? implicitHeight : 0
    padding: framed ? Theme.l : 0
    color: framed ? Theme.surface : "transparent"
    border.width: framed && !Theme.dark ? 1 : 0
    spacing: 0

    Item {
        width: parent.width; height: dots.height + Theme.s
        Txt { kind: "over"; text: "Mornings"; anchors.verticalCenter: parent.verticalCenter }
        DayDots { id: dots; days: root.week; anchors { right: parent.right; verticalCenter: parent.verticalCenter } }
    }
    Repeater {
        model: [root.morning, root.addons]
        ListRow {
            required property var modelData
            required property int index
            visible: modelData.count > 0 && !modelData.doneToday
            height: visible ? implicitHeight : 0
            divider: false
            title: modelData.title
            subtitle: "~" + modelData.minutes + " min · " + modelData.count + " stretches"
                      + (modelData.id === "addons" ? " · evening or after training" : "")
            trailing: Btn {
                text: "Start"
                Accessible.name: "Start " + modelData.title
                onClicked: Nav.open("Stretch", {routine: modelData.id})
            }
        }
    }
    Btn {
        kind: "text"
        text: "Why stretch in the morning?"
        onClicked: Nav.sheet("WhySheet", {
            title: "Why stretch in the morning?",
            lines: ["A fixed time makes it a habit: about 12 minutes after you get up.",
                    "Static holds are fine here: there is no training right after.",
                    "Before training you get a moving warm-up instead.",
                    "Add-ons cover what the morning routine misses: wrists, inner thighs, spine rotation."],
            source: "Your plan · daily stretch (ADR-028)"})
    }
}
