import QtQuick

// SE-2 Equipment per place: the real dumbbells and other kit of one place.
// The planner only suggests weights that exist here (P4, P11).
AppScreen {
    id: root
    page: true                                // keeps the rail on wide windows (UI spec DW-4)
    property string place: "home"             // home | gym | limited
    readonly property var kit: { App.watch(App.rev); return ProfileVM.kit(place) }
    readonly property var p: { App.watch(App.rev); return ProfileVM.profile() }
    readonly property bool kg: App.units === "kg"
    readonly property string placeName: place === "gym" ? "Gym" : place === "limited" ? "Limited" : "Home"
    title: placeName + " equipment"

    function inUnit(lb) { return kg ? Math.round(lb * 0.45359237 * 2) / 2 : lb }

    Txt { kind: "over"; text: root.kg ? "Dumbbells (kg, about)" : "Dumbbells (lb)" }
    Flow {
        width: parent.width; spacing: Theme.s
        Repeater {
            // the usual weights, plus any other weight this place already has
            model: {
                const all = ProfileVM.dumbbellChoices().slice()
                for (const w of root.kit.dumbbells) if (all.indexOf(w) < 0) all.push(w)
                return all.sort((a, b) => a - b)
            }
            Chip {
                required property var modelData
                compact: true
                text: String(root.inUnit(modelData))
                checked: root.kit.dumbbells.indexOf(modelData) >= 0
                Accessible.name: text + " " + App.units
                onClicked: ProfileVM.toggleDumbbell(root.place, modelData)
            }
        }
    }
    AddWeight {
        units: App.units
        onAdd: lb => { if (!ProfileVM.addDumbbell(root.place, lb)) Nav.snack("That weight is already in the list.") }
    }
    Txt {
        width: parent.width; kind: "label"; muted: true
        text: root.kit.dumbbells.length === 0 ? "No dumbbells here: plans use body weight and the kit below."
                                              : "Filled = you have a pair of these."
    }

    Txt { kind: "over"; topPadding: Theme.s; text: "Other (tap to toggle)" }
    Flow {
        width: parent.width; spacing: Theme.s
        Repeater {
            model: ProfileVM.otherItems()
            Chip {
                required property string modelData
                text: modelData
                checked: root.kit.other.indexOf(modelData) >= 0
                onClicked: ProfileVM.toggleOther(root.place, modelData)
            }
        }
    }

    Txt { kind: "over"; topPadding: Theme.s; text: "Space" }
    Card {
        padding: Theme.m; spacing: 0
        ListRow {
            divider: false; title: "Small space"; subtitle: "No moves that need room to step or swing"
            trailing: Toggle { checked: root.p.smallSpace; onToggled: v => ProfileVM.setSmallSpace(v) }
        }
        ListRow {
            title: "Quiet only"; subtitle: "No jumps or dropped weights"
            trailing: Toggle { checked: root.p.quietOnly; onToggled: v => ProfileVM.setQuietOnly(v) }
        }
    }
    Txt {
        width: parent.width; kind: "caption"; muted: true
        text: "Used by Train now when you pick " + root.placeName.toLowerCase()
            + ". Weights are your real dumbbells, so suggested loads always exist. Space options apply to every place."
    }
}
