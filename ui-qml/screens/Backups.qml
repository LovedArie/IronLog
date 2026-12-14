import QtQuick
import QtQuick.Dialogs

// AC-5 Backups and CSV export: undo a disaster; take the data elsewhere.
AppScreen {
    id: root
    page: true                                // keeps the rail on wide windows (UI spec DW-4)
    title: "Backups & CSV export"
    property int tick: 0
    property var backups: { App.watch(App.rev); App.watch(root.tick); return BackupVM.backups() }
    property var contents: { App.watch(App.rev); return BackupVM.exportContents() }
    property string exported: ""            // path of the last export
    property string error: ""

    function exportTo(folder) {
        const result = BackupVM.exportCsv(folder)
        root.exported = result.ok ? result.path : ""
        root.error = result.ok ? "" : "The export failed: " + result.error
        if (result.ok) Nav.snack("Exported " + BackupVM.exportFileName(), "Show", () => BackupVM.showInFolder(result.path))
    }

    FolderDialog {
        id: folderPicker
        title: "Where should the export go?"
        currentFolder: BackupVM.defaultExportFolder()
        onAccepted: root.exportTo(selectedFolder)
    }

    Card {
        spacing: 0
        Txt { width: parent.width; kind: "title"; text: "Automatic backups" }
        Txt { width: parent.width; muted: true; text: "One a day, the last 7, on this device. They work without an account." }
        Item { width: 1; height: Theme.s }
        Repeater {
            model: root.backups
            ListRow {
                id: row
                required property var modelData
                title: modelData.label
                subtitle: modelData.size
                trailing: Btn {
                    text: "Restore"
                    Accessible.name: "Restore the backup of " + row.modelData.day
                    onClicked: Nav.sheet("RestoreSheet", {path: row.modelData.path, day: row.modelData.day})
                }
            }
        }
        Txt {
            width: parent.width; muted: true; visible: root.backups.length === 0
            text: "No backups yet. The first one is made when the app starts with a log to copy."
        }
        Item { width: 1; height: Theme.s }
        Btn {
            kind: "tonal"; text: "Back up now"
            onClicked: {
                const ok = BackupVM.backupNow()
                root.tick++
                Nav.snack(ok ? "Backed up: today's copy is up to date" : "The backup failed. Your log is unchanged.")
            }
        }
        Txt { width: parent.width; kind: "caption"; muted: true; wrapMode: Text.WrapAnywhere; text: "Folder: " + BackupVM.backupFolder() }
    }

    Card {
        Txt { width: parent.width; kind: "title"; text: "CSV export" }
        Txt { width: parent.width; muted: true; text: "One zip file, " + BackupVM.exportFileName() + ", with a CSV file per record type:" }
        Flow {
            width: parent.width; spacing: Theme.s
            Repeater {
                model: root.contents
                Badge { required property var modelData; text: modelData.name + " · " + modelData.rows }
            }
        }
        Txt { width: parent.width; text: "Photos are never exported. Notes on body limitations stay here too." }
        Rectangle {
            width: parent.width; height: preview.implicitHeight + 2 * Theme.s
            radius: Theme.s; color: Theme.surfaceVariant; clip: true
            Text {
                id: preview
                x: Theme.s; y: Theme.s; width: parent.width - 2 * Theme.s
                text: BackupVM.exportPreview("sets.csv", 3)
                font.family: "Consolas"; font.pixelSize: 11; color: Theme.ink
                wrapMode: Text.NoWrap; elide: Text.ElideRight
            }
            Accessible.role: Accessible.StaticText
            Accessible.name: "The first lines of sets.csv"
        }
        Txt { width: parent.width; kind: "caption"; muted: true; text: "ISO dates, the unit each record was logged in, empty cells for what you didn't fill in." }
        Txt {
            width: parent.width; visible: root.exported !== ""; wrapMode: Text.WrapAnywhere
            text: "✓ Saved to " + root.exported
        }
        Txt { width: parent.width; visible: root.error !== ""; color: Theme.danger; font.weight: Font.DemiBold; text: "▲ " + root.error }
        Btn { visible: root.exported !== ""; text: "Show in folder"; onClicked: BackupVM.showInFolder(root.exported) }
    }

    footer: [
        PrimaryButton { text: "EXPORT CSV TO DOCUMENTS"; onClicked: root.exportTo("") },
        Btn { fill: true; text: "Export to another folder…"; onClicked: folderPicker.open() }
    ]
}
