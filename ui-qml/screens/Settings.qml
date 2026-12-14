import QtQuick

// SE-1 Settings: everything first run asked, plus how the app behaves.
// Rows are grouped in cards. Each switch saves at once; nothing here needs
// a Save button.
AppScreen {
    id: root
    page: true                                // keeps the rail on wide windows (UI spec DW-4)
    title: "Settings"
    readonly property var p: { App.watch(App.rev); return ProfileVM.profile() }
    // Rows that only mean something on a device you hold (UI spec DW-8).
    readonly property bool handheld: ["windows", "linux", "osx"].indexOf(Qt.platform.os) < 0

    component Group: Txt { kind: "over"; topPadding: Theme.s }
    component Rows: Card { padding: Theme.m; spacing: 0 }

    // ---- profile ----
    Group { text: "Profile" }
    Rows {
        ListRow { divider: false; title: "Goal program"; value: root.p.goalName; chevron: true; onClicked: Nav.sheet("ProfileGoalSheet") }
        ListRow { title: "Training days"; value: root.p.daysText; chevron: true; onClicked: Nav.sheet("ProfileDaysSheet") }
        ListRow { title: "Body limitations"; subtitle: root.p.limitsText; chevron: true; onClicked: Nav.open("Limits") }
        ListRow { title: "Sport"; value: root.p.sportText; chevron: true; onClicked: Nav.open("Sport") }
    }

    // ---- places ----
    Group { text: "Places & equipment" }
    Rows {
        ListRow { divider: false; title: "Home"; subtitle: root.p.home; chevron: true; onClicked: Nav.open("Equipment", { place: "home" }) }
        ListRow { title: "Gym"; subtitle: root.p.gym; chevron: true; onClicked: Nav.open("Equipment", { place: "gym" }) }
        ListRow { title: "Limited"; subtitle: root.p.limited; chevron: true; onClicked: Nav.open("Equipment", { place: "limited" }) }
    }

    // ---- training ----
    Group { text: "Training" }
    Rows {
        ListRow {
            divider: false; title: "Training weights in"
            trailing: Segmented {
                width: 132; implicitHeight: 40; height: 40
                labels: ["lb", "kg"]
                index: App.units === "kg" ? 1 : 0
                onPicked: i => App.units = (i === 1 ? "kg" : "lb")
            }
        }
        ListRow {
            title: "Body weight in"
            trailing: Segmented {
                width: 132; implicitHeight: 40; height: 40
                labels: ["lb", "kg"]
                index: App.bodyUnits === "kg" ? 1 : 0
                onPicked: i => App.bodyUnits = (i === 1 ? "kg" : "lb")
            }
        }
        ListRow {
            title: "Default rest"
            trailing: [
                Btn { kind: "tonal"; text: "−"; width: Theme.tap; enabled: root.p.restSeconds > 15; Accessible.name: "Less rest"; onClicked: ProfileVM.setRestSeconds(root.p.restSeconds - 15) },
                Txt { anchors.verticalCenter: parent.verticalCenter; width: 52; horizontalAlignment: Text.AlignHCenter; kind: "title"; text: root.p.restSeconds + " s" },
                Btn { kind: "tonal"; text: "+"; width: Theme.tap; enabled: root.p.restSeconds < 600; Accessible.name: "More rest"; onClicked: ProfileVM.setRestSeconds(root.p.restSeconds + 15) }
            ]
        }
        ListRow { visible: root.handheld; title: "Keep screen on in a session"; trailing: Toggle { checked: Prefs.keepAwake; onToggled: v => Prefs.keepAwake = v } }
        ListRow { title: "Sounds"; subtitle: "Rest timer and stretch cues"; trailing: Toggle { checked: Prefs.sounds; onToggled: v => Prefs.sounds = v } }
        ListRow { visible: root.handheld; title: "Vibration"; trailing: Toggle { checked: Prefs.vibration; onToggled: v => Prefs.vibration = v } }
    }

    // ---- game ----
    Group { text: "Game" }
    Rows {
        ListRow {
            divider: false; title: "Play it like a game"
            subtitle: App.gameOn ? "Levels, body map and quests are on" : "Off: plain progress. Nothing is lost; switch back any time"
            trailing: Toggle { checked: App.gameOn; onToggled: v => App.gameOn = v }
        }
    }

    // ---- look ----
    Group { text: "Look" }
    Rows {
        ListRow {
            divider: false; title: "Theme"
            trailing: Segmented {
                width: 216; implicitHeight: 40; height: 40
                labels: ["System", "Light", "Dark"]
                index: Math.max(0, ["system", "light", "dark"].indexOf(Prefs.theme))
                onPicked: i => Prefs.theme = ["system", "light", "dark"][i]
            }
        }
        ListRow { title: "Reduce motion"; subtitle: "No slides, pulses or confetti"; trailing: Toggle { checked: Prefs.reduceMotion; onToggled: v => Prefs.reduceMotion = v } }
        ListRow {
            title: "Exercise pictures"
            trailing: [
                Rectangle {
                    width: 48; height: 40; radius: 6; color: "#FFFFFF"; clip: true
                    anchors.verticalCenter: parent.verticalCenter
                    visible: preview.status === Image.Ready
                    Image {
                        id: preview
                        anchors.fill: parent
                        source: { Prefs.picChar; App.watch(App.rev); return App.howUrl("boxsquat") }
                        fillMode: Image.PreserveAspectFit
                        sourceSize.width: 240
                    }
                },
                Segmented {
                    width: 132; implicitHeight: 40; height: 40
                    labels: ["Man", "Woman"]
                    index: Prefs.picChar === "woman" ? 1 : 0
                    onPicked: i => Prefs.picChar = (i === 1 ? "woman" : "man")
                }
            ]
        }
    }

    // ---- privacy and data ----
    Group { text: "Privacy & data" }
    Rows {
        ListRow { divider: false; title: "Account & sync"; value: SyncVM.shortStatus; chevron: true; onClicked: Nav.open("Account") }
        ListRow { title: "Backups & CSV export"; chevron: true; onClicked: Nav.open("Backups") }
        ListRow {
            title: "Undo"
            subtitle: App.canUndo ? App.undoText : "Nothing to undo"
            trailing: [
                Btn { kind: "tonal"; text: "Undo"; enabled: App.canUndo; onClicked: App.undo() },
                Btn { kind: "tonal"; text: "Redo"; enabled: App.canRedo; onClicked: App.redo() }
            ]
        }
    }

    // ---- set-up ----
    Group { text: "Set-up" }
    Rows {
        ListRow {
            divider: false; title: "Replay first run"; subtitle: "Go through the questions again. Your log stays."
            chevron: true
            onClicked: Nav.open("Onboarding", { replay: true })
        }
        ListRow {
            title: "Load sample data"; subtitle: "Replaces your log with a made-up one. Undo brings yours back."
            chevron: true
            onClicked: { App.loadDemo(); Nav.snack("Sample data loaded", "Undo", function() { App.undo() }) }
        }
    }

    // ---- about ----
    Group { text: "About" }
    Rows {
        ListRow { divider: false; title: "IronLog"; value: "Version " + App.version }
        ListRow { title: "Not medical advice"; subtitle: "General training guidance. Stop on sharp pain; ask a doctor when unsure." }
        Rectangle { width: parent.width; height: 1; color: Theme.surfaceVariant }
        Txt { width: parent.width; topPadding: Theme.s; text: "Your log is stored at" }
        Txt { width: parent.width; kind: "caption"; muted: true; wrapMode: Text.WrapAnywhere; text: App.dataPath }
    }
}
