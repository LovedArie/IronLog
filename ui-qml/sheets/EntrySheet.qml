import QtQuick

// LG-2 Entry sheet: one entry of a day (the content is EntryDetail).
//   Nav.sheet("EntrySheet", {entryType: "session", entryId: "…", iso: "2026-11-22"})
Sheet {
    id: root
    property string entryType: "session"     // session | sets | cardio | stretch | checkin
    property string entryId: ""
    property string iso: App.today
    title: detail.info.found ? detail.info.title : "Entry"
    spacing: Theme.s

    EntryDetail {
        id: detail
        entryType: root.entryType; entryId: root.entryId; iso: root.iso
        onDeleted: root.close()
    }

    footer: PrimaryButton { text: "DONE"; onClicked: root.close() }
}