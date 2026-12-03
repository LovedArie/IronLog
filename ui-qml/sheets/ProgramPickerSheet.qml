import QtQuick

// Goal program (YU-6, F6): what a week should hold. Programs are data
// (data/programs/*.json); picking one changes the weekly quest and the
// per-muscle targets, never the log.
Sheet {
    id: root
    property var list: { App.watch(App.rev); return GameVM.programs() }
    title: "Goal program"
    Txt { width: parent.width; kind: "label"; muted: true; text: "Sets your week and your per-muscle targets. You can change it any time; nothing you logged is lost." }
    Repeater {
        model: root.list
        ChoiceCard {
            required property var modelData
            title: modelData.name
            subtitle: modelData.blurb + "\n" + modelData.week
            selected: modelData.current
            onClicked: {
                if (modelData.current) { root.close(); return }
                const name = modelData.name
                GameVM.setProgram(modelData.id)
                root.close()
                Nav.snack("Goal program: " + name, "Undo", () => App.undo())
            }
        }
    }
    footer: Btn { kind: "secondary"; fill: true; text: "Close"; onClicked: root.close() }
}
