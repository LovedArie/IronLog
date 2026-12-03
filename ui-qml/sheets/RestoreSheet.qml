import QtQuick

// AC-5 "Restore?": replace the log with a daily backup. It can be undone.
//   Nav.sheet("RestoreSheet", {path: "…/backups/ironlog-2026-11-22.json", day: "Sun 22"})
Sheet {
    id: root
    property string path: ""
    property string day: ""
    title: "Restore " + day + "'s backup?"

    Txt { width: parent.width; text: "This replaces your log with " + root.day + "'s backup. Changes made after " + root.day + " are replaced. You can undo this." }

    footer: [
        PrimaryButton {
            text: "RESTORE"
            onClicked: {
                const result = BackupVM.restore(root.path)
                root.close()
                if (result.ok) Nav.snack("Log restored from " + result.label + "'s backup", "Undo", () => App.undo())
                else Nav.snack(result.error)
            }
        },
        Btn { fill: true; text: "Cancel"; onClicked: root.close() }
    ]
}
