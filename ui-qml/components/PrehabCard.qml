import QtQuick

// The prehab row of Today's card 3 (CP-5, F28):
//   "Prehab · knee stability · stage 1 · ~10 min · 1 of 3 this week  [Start]"
//   PrehabCard { }                     its own card
//   PrehabCard { framed: false }       the row only, inside another Card
// `active` is false when there is no block for this user or the week's
// blocks are done: the card then takes no room (height 0, invisible).
Card {
    id: root
    property bool framed: true
    property var block: { App.watch(App.rev); return CoachVM.prehab() }
    readonly property bool active: block.show === true

    visible: active
    height: active ? implicitHeight : 0
    padding: framed ? Theme.l : 0
    color: framed ? Theme.surface : "transparent"
    border.width: framed && !Theme.dark ? 1 : 0
    spacing: 0

    ListRow {
        divider: false
        title: "Prehab · " + (root.block.title || "")
        subtitle: root.block.meta || ""
        tappable: true
        onClicked: Nav.open("Prehab")
        trailing: Btn {
            text: "Start"
            Accessible.name: "Start prehab"
            onClicked: Nav.open("Prehab")
        }
    }
}
