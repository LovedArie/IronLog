import QtQuick

// AC-3 Account and sync — is the log safe, and is it shared? (F16)
// Signed out: "This phone only" + Join / Sign in. Signed in: the status,
// this account's devices, and Sign out. Opened from Settings → Account & sync.
AppScreen {
    id: root
    title: "Account & sync"
    property bool askedSync: false            // show the result of OUR Sync now as a snack

    readonly property bool signedIn: AccountVM.signedIn
    readonly property color toneColor: AccountVM.tone === "on" ? Theme.statusOn
                                     : AccountVM.tone === "info" ? Theme.primary
                                     : AccountVM.tone === "danger" ? Theme.danger : Theme.outline

    Component.onCompleted: AccountVM.refreshDevices()
    Connections {
        target: AccountVM
        function onSynced(ok, note) {
            if (!root.askedSync) return
            root.askedSync = false
            Nav.snack(ok ? "Synced · " + note : AccountVM.statusText)
        }
    }

    // ---- status ----
    Card {
        Row {
            width: parent.width; spacing: Theme.m
            Txt { kind: "headline"; color: root.toneColor; text: AccountVM.icon }
            Column {
                width: parent.width - 40
                Txt { width: parent.width; kind: "title"; text: AccountVM.statusText }
                Txt {
                    width: parent.width; kind: "label"; muted: true
                    text: root.signedIn ? "Signed in as " + AccountVM.user + " · " + AccountVM.serverHost
                                        : "No account. Nothing leaves this phone."
                }
            }
        }
    }
    // Signed out by another device, or why the last sync failed.
    Card {
        accent: AccountVM.status === "error" ? "alert" : "warn"
        visible: AccountVM.problem !== "" && AccountVM.status !== "offline" && AccountVM.status !== "error"
        Txt { width: parent.width; text: AccountVM.problem }
    }

    // ---- signed out ----
    Card {
        visible: !root.signedIn
        accent: "info"
        Txt { width: parent.width; kind: "title"; text: "Two devices, one log" }
        Txt {
            width: parent.width
            text: AccountVM.boundUser === ""
                  ? "Join with an invite, or sign in. What you logged so far uploads on the first sync."
                  : "This phone's log belongs to " + AccountVM.boundUser + ". Sign in as " + AccountVM.boundUser + " to sync it again."
        }
    }

    // ---- signed in: devices ----
    Txt { visible: root.signedIn; kind: "over"; topPadding: Theme.s; text: "Devices" }
    Card {
        visible: root.signedIn
        padding: Theme.m; spacing: 0
        Repeater {
            model: AccountVM.devices
            ListRow {
                required property int index
                required property var modelData
                divider: index > 0
                title: modelData.label
                subtitle: modelData.seen
                value: modelData.thisDevice ? "" : "Sign out"
                chevron: !modelData.thisDevice
                onClicked: if (!modelData.thisDevice) Nav.sheet("SignOutSheet", {deviceId: modelData.id, label: modelData.label})
            }
        }
        Txt {
            width: parent.width; kind: "label"; muted: true
            visible: AccountVM.devices.length === 0
            text: "The list appears after the next sync."
        }
    }
    Card {
        visible: root.signedIn
        accent: "info"
        Txt { width: parent.width; kind: "title"; text: "Two devices, one log" }
        Txt {
            width: parent.width
            text: "There is no conflict screen: both devices' records are kept, the newest edit wins for the same record, and a delete beats an older edit."
        }
    }

    // ---- always ----
    Txt { kind: "over"; topPadding: Theme.s; text: "On this device" }
    Card {
        padding: Theme.m; spacing: 0
        ListRow {
            divider: false; title: "Backups & CSV export"
            subtitle: "Daily copies on this device; export a file to keep elsewhere"
            chevron: true
            onClicked: Nav.open("Backups")
        }
        Rectangle { width: parent.width; height: 1; color: Theme.surfaceVariant }
        Txt { width: parent.width; topPadding: Theme.s; text: "Your log is stored at" }
        Txt { width: parent.width; kind: "caption"; muted: true; wrapMode: Text.WrapAnywhere; text: App.dataPath }
    }
    Btn {
        visible: root.signedIn
        kind: "danger"
        text: "Sign out of this phone"
        onClicked: Nav.sheet("SignOutSheet", {})
    }

    // One footer, buttons shown by state (a Column skips invisible children).
    footer: [
        PrimaryButton {
            visible: root.signedIn
            text: AccountVM.status === "syncing" ? "SYNCING…"
                : AccountVM.status === "offline" || AccountVM.status === "error" ? "TRY AGAIN" : "SYNC NOW"
            enabled: AccountVM.status !== "syncing"
            onClicked: { root.askedSync = true; AccountVM.syncNow() }
        },
        PrimaryButton { visible: !root.signedIn; text: "JOIN WITH AN INVITE"; onClicked: Nav.open("Join") },
        Btn { visible: !root.signedIn; fill: true; kind: "text"; text: "Sign in"; onClicked: Nav.open("SignIn") }
    ]
}
