import QtQuick

// LG-2 One entry of a day: its sets (Edit, Delete) or its lines, and Delete
// for the whole entry. A delete happens at once; the snackbar offers Undo (G12).
// Shown in the entry sheet, and in the Log's side pane on a wide window.
Column {
    id: root
    property string entryType: "session"     // session | sets | cardio | stretch | checkin
    property string entryId: ""
    property string iso: App.today
    property var info: { App.watch(App.rev); return LogVM.entry(root.entryType, root.entryId, root.iso) }
    signal deleted()
    width: parent ? parent.width : 0
    spacing: Theme.s

    Txt { width: parent.width; muted: true; text: root.info.found ? root.info.meta : "This entry isn't in the log any more." }

    Repeater {
        model: root.info.sets
        ListRow {
            id: setRow
            required property var modelData
            title: modelData.name
            subtitle: modelData.text + (modelData.type === "warmup" ? " · warm-up" : modelData.type !== "working" ? " · " + modelData.type : "")
                      + (modelData.note !== "" ? " · " + modelData.note : "")
            trailing: [
                Badge { anchors.verticalCenter: parent.verticalCenter; kind: "pr"; text: "PR"; visible: setRow.modelData.pr },
                Btn { kind: "text"; text: "Edit"; Accessible.name: "Edit " + setRow.modelData.name + " " + setRow.modelData.text
                      onClicked: Nav.sheet("SetEditSheet", {setId: setRow.modelData.id}) },
                Btn { kind: "text"; text: "Delete"; Accessible.name: "Delete " + setRow.modelData.name + " " + setRow.modelData.text
                      onClicked: if (LogVM.deleteSet(setRow.modelData.id)) Nav.snack("Set deleted", "Undo", () => App.undo()) }
            ]
        }
    }

    Repeater {
        model: root.info.lines
        Txt { required property string modelData; width: parent.width; text: modelData }
    }

    Btn {
        visible: root.info.found
        kind: "danger"; fill: true
        text: root.entryType === "checkin" ? "Delete check-in" : "Delete the whole entry"
        onClicked: {
            const name = root.info.title
            if (!LogVM.deleteEntry(root.entryType, root.entryId, root.iso)) return
            root.deleted()
            Nav.snack(name + " deleted", "Undo", () => App.undo())
        }
    }
}