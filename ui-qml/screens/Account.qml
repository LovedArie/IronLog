import QtQuick

// AC-3 Account and sync — the honest version for an app without a server
// yet: the log lives on this phone only. Nothing here signs in or syncs;
// it says what works today and what arrives with the server (v0.5).
AppScreen {
    id: root
    title: "Account & sync"

    Card {
        Row {
            width: parent.width; spacing: Theme.m
            Txt { kind: "headline"; muted: true; text: "○" }
            Column {
                width: parent.width - 40
                Txt { width: parent.width; kind: "title"; text: "This phone only" }
                Txt { width: parent.width; kind: "label"; muted: true; text: "No account. Nothing leaves this phone." }
            }
        }
    }

    Txt { kind: "over"; topPadding: Theme.s; text: "What that means" }
    Card {
        Repeater {
            model: ["Your log, settings and photos are saved on this phone, after every change.",
                    "The app works fully without an account or a connection.",
                    "If this phone is lost, the log is lost too — unless you keep a backup somewhere else."]
            Row {
                required property string modelData
                width: parent.width; spacing: Theme.s
                Txt { text: "•"; muted: true }
                Txt { width: parent.width - 20; text: parent.modelData }
            }
        }
    }

    Txt { kind: "over"; topPadding: Theme.s; text: "Works now" }
    Card {
        padding: Theme.m; spacing: 0
        ListRow {
            divider: false; title: "Backups & CSV export"
            subtitle: "Daily copies on this phone; export a file to keep elsewhere"
            chevron: true
            onClicked: Nav.open("Backups")
        }
        Rectangle { width: parent.width; height: 1; color: Theme.surfaceVariant }
        Txt { width: parent.width; topPadding: Theme.s; text: "Your log is stored at" }
        Txt { width: parent.width; kind: "caption"; muted: true; wrapMode: Text.WrapAnywhere; text: App.dataPath }
    }

    Txt { kind: "over"; topPadding: Theme.s; text: "Comes with the server" }
    Card {
        accent: "info"
        Txt { width: parent.width; kind: "title"; text: "Two devices, one log" }
        Txt {
            width: parent.width
            text: "Sync is not in this version. It needs an IronLog server, which is not built yet. When it arrives you join with an invite, and what you logged so far uploads on the first sync."
        }
        Txt {
            width: parent.width; kind: "label"; muted: true
            text: "There will be no conflict screen: both devices' records are kept, the newest edit wins for the same record, and a delete beats an older edit."
        }
    }
}
