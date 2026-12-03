import QtQuick

// Settings → Goal program: pick one of the built-in programs.
Sheet {
    id: root
    title: "Goal program"
    readonly property string current: { App.watch(App.rev); return ProfileVM.profile().goal }
    Repeater {
        model: ProfileVM.goals()
        ChoiceCard {
            required property var modelData
            title: modelData.name
            subtitle: modelData.blurb
            selected: root.current === modelData.id
            onClicked: { ProfileVM.setGoal(modelData.id); root.close() }
        }
    }
    Txt { width: parent.width; kind: "caption"; muted: true; text: "Your log stays as it is; only the weekly plan changes." }
}
