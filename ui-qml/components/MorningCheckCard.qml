import QtQuick

// Today notice 1 (TD-3): "How's your knee this morning? 0–10", asked the
// morning after a pain report or flare-up. One tap answers it; the outcome
// is said in words. Invisible and zero height when nothing is pending.
Card {
    id: root
    readonly property var check: App.rev >= 0 ? BodyVM.pendingMorningCheck() : ({})
    readonly property bool active: check.joint !== undefined
    visible: active
    height: active ? implicitHeight : 0
    accent: "info"
    Txt { width: parent.width; kind: "title"; text: root.active ? root.check.title : "" }
    Txt { width: parent.width; kind: "label"; muted: true; text: root.active ? root.check.text + " 0 = nothing · 10 = worst" : "" }
    PainScale {
        onPicked: level => {
            const outcome = BodyVM.answerMorning(level)
            if (outcome !== "") Nav.snack(outcome)
        }
    }
    Disclaimer { text: "General guidance, not medical advice. IronLog never diagnoses." }
}
