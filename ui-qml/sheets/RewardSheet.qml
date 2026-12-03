import QtQuick

// Your weekly reward (YU-5, ADR-022): the user's own treat, shown when a
// weekly quest is complete. The app never suggests food or "cheat" rewards.
Sheet {
    id: root
    title: "Your weekly reward"
    function save() { GameVM.setReward(field.text); root.close() }
    Txt { width: parent.width; text: "Shown when you complete a weekly quest. Anything that feels like a treat to you." }
    Field {
        id: field
        label: "Reward"
        placeholder: "A film, a long bath, a new book…"
        text: GameVM.reward()
        onAccepted: root.save()
    }
    footer: PrimaryButton { text: "SAVE"; onClicked: root.save() }
}
