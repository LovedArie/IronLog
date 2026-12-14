import QtQuick

// AC-3 Account and sync — is the log safe and shared; which devices are
// signed in. Signed out, the app still works fully: the log lives on this
// phone only.
AppScreen {
    id: root
    page: true                                // keeps the rail on wide windows (UI spec DW-4)
    title: "Account & sync"
    readonly property string st: SyncVM.state

    Component.onCompleted: SyncVM.refreshDevices()
    Connections {
        target: SyncVM
        function onSynced(fromOtherDevices, byHand) {
            SyncVM.refreshDevices()
            if (!byHand) return
            Nav.snack(fromOtherDevices > 0
                ? "Synced · " + fromOtherDevices + (fromOtherDevices === 1 ? " change" : " changes") + " from your other device"
                : "Synced · nothing new")
        }
    }

    // ---- status ----
    Card {
        accent: root.st === "error" ? "alert" : ""
        Row {
            width: parent.width; spacing: Theme.m
            Txt {
                kind: "headline"; text: SyncVM.icon
                color: root.st === "synced" ? Theme.statusOn : root.st === "error" ? Theme.danger
                     : root.st === "syncing" ? Theme.primary : Theme.inkMuted
            }
            Column {
                width: parent.width - 40
                Txt { width: parent.width; kind: "title"; text: SyncVM.statusText }
                Txt {
                    width: parent.width; kind: "label"; muted: true
                    text: SyncVM.signedIn ? "Signed in as " + SyncVM.username + " · " + SyncVM.server
                                          : "No account. Nothing leaves this device."
                }
            }
        }
    }

    // ---- signed out ----
    Card {
        visible: !SyncVM.signedIn
        Repeater {
            model: ["Your log and settings are saved on this device, after every change.",
                    "The app works fully without an account or a connection.",
                    "With an account, your phone and your PC share one log. What you logged so far uploads on the first sync."]
            Row {
                required property string modelData
                width: parent.width; spacing: Theme.s
                Txt { text: "•"; muted: true }
                Txt { width: parent.width - 20; text: parent.modelData }
            }
        }
    }

    // ---- devices ----
    Txt { kind: "over"; topPadding: Theme.s; text: "Devices"; visible: SyncVM.signedIn && SyncVM.devices.length > 0 }
    Card {
        visible: SyncVM.signedIn && SyncVM.devices.length > 0
        padding: Theme.m; spacing: 0
        Repeater {
            model: SyncVM.devices
            ListRow {
                id: deviceRow
                required property var modelData
                required property int index
                divider: index > 0
                title: modelData.name + (modelData.current ? " · this device" : "")
                subtitle: modelData.when
                trailing: Btn {
                    visible: !deviceRow.modelData.current
                    kind: "text"; text: "Sign out ›"
                    onClicked: Nav.sheet("SignOutSheet", { deviceId: deviceRow.modelData.id, deviceName: deviceRow.modelData.name })
                }
            }
        }
    }

    Card {
        visible: SyncVM.signedIn
        accent: "info"
        Txt { width: parent.width; kind: "title"; text: "Two devices, one log" }
        Txt {
            width: parent.width; kind: "label"; muted: true
            text: "There is no conflict screen. Both devices' records are kept, the newest edit wins for the same record, and a delete beats an older edit."
        }
        Txt {
            width: parent.width; kind: "label"; muted: true
            text: "Progress photos stay on the device that took them. They are not synced yet."
        }
    }

    // ---- always there ----
    Card {
        padding: Theme.m; spacing: 0
        ListRow {
            divider: false; title: "Backups & CSV export"
            subtitle: "Daily copies on this device; export a file to keep elsewhere"
            chevron: true
            onClicked: Nav.open("Backups")
        }
    }

    Btn {
        visible: SyncVM.signedIn
        fill: true; kind: "text"
        text: "Sign out of this device"
        onClicked: Nav.sheet("SignOutSheet", {})
    }

    footer: [
        PrimaryButton {
            visible: SyncVM.signedIn
            enabled: root.st !== "syncing"
            text: root.st === "syncing" ? "SYNCING…" : root.st === "error" || root.st === "offline" ? "TRY AGAIN" : "SYNC NOW"
            onClicked: SyncVM.syncNow()
        },
        PrimaryButton { visible: !SyncVM.signedIn; text: "JOIN WITH AN INVITE"; onClicked: Nav.replace("Join") },
        Btn { visible: !SyncVM.signedIn; fill: true; kind: "text"; text: "Sign in"; onClicked: Nav.replace("SignIn") }
    ]
}
