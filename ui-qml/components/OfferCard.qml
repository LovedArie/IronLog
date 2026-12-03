import QtQuick

// Today's offer card (UI spec CP-1, notice 4 in TD-3): "Ready for…" or
// "Goal tests are due". One card at a time; nothing changes unless the user
// says yes; "Not now" hides it for 7 days.
//
//   OfferCard {}        // invisible and 0 high when there is no offer
Card {
    id: root
    readonly property var offer: App.rev >= 0 ? RulesVM.currentOffer() : ({})
    readonly property bool active: offer.id !== undefined
    visible: active
    height: active ? implicitHeight : 0
    accent: "info"

    function accept() {
        if (root.offer.tests) { Nav.open("GoalTests"); return }
        const text = RulesVM.respond(root.offer.id, true)
        if (text !== "") Nav.snack(text, "Undo", () => App.undo())
    }
    function notNow() {
        const text = RulesVM.respond(root.offer.id, false)
        if (text !== "") Nav.snack(text, "Undo", () => App.undo())
    }

    Txt { width: parent.width; kind: "over"; text: root.offer.over || "" }
    Txt { width: parent.width; kind: "title"; text: root.offer.title || "" }
    Txt { width: parent.width; kind: "label"; text: root.offer.text || "" }
    Flow {
        width: parent.width; spacing: Theme.s
        Btn { kind: "primary"; minHeight: Theme.tap; fontSize: 14; text: root.offer.accept || "Add it"; onClicked: root.accept() }
        Btn { kind: "text"; text: "Not now"; onClicked: root.notNow() }
        WhyButton { title: root.offer.title || "Why?"; lines: root.offer.why || []; source: root.offer.source || "" }
    }
}
