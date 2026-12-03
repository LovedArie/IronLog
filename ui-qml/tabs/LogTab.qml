import QtQuick

// LG-1 Log: everything that happened, day by day. Pick a day on the strip,
// tap an entry to fix it, add anything by hand for any of the last 4 weeks.
TabPage {
    id: root
    title: "Log"
    property string day: App.today
    property var days: { App.watch(App.rev); return LogVM.days(28) }
    property var entries: { App.watch(App.rev); return LogVM.entries(root.day) }
    property string pause: { App.watch(App.rev); return LogVM.pauseOn(root.day) }
    readonly property string dayName: App.dayLabel(root.day)

    actions: [
        Btn { kind: "text"; text: "Undo"; enabled: App.canUndo; onClicked: App.undo(); Accessible.name: "Undo " + App.undoText },
        Btn { kind: "text"; text: "Redo"; enabled: App.canRedo; onClicked: App.redo() }
    ]

    // The day strip: scrolls sideways, today at the right end.
    Flickable {
        id: strip
        width: parent.width; height: 68
        contentWidth: stripRow.width
        flickableDirection: Flickable.HorizontalFlick
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        Component.onCompleted: contentX = Math.max(0, contentWidth - width)
        onWidthChanged: contentX = Math.max(0, contentWidth - width)
        Row {
            id: stripRow
            spacing: Theme.xs
            Repeater {
                model: root.days
                Rectangle {
                    id: cell
                    required property var modelData
                    readonly property bool picked: modelData.iso === root.day
                    width: 48; height: 64; radius: Theme.radius
                    color: picked ? Theme.primary : "transparent"
                    border.width: modelData.today && !picked ? 1 : 0
                    border.color: Theme.outline
                    Accessible.role: Accessible.RadioButton
                    Accessible.name: modelData.label + (modelData.entries > 0 ? ", " + modelData.entries + " logged" : ", nothing logged")
                    Accessible.checked: picked
                    Column {
                        anchors.centerIn: parent
                        spacing: 2
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: cell.modelData.weekday; font.pixelSize: 12; color: cell.picked ? Theme.inkOnPrimary : Theme.inkMuted }
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: cell.modelData.day; font.pixelSize: 18; font.weight: Font.DemiBold; color: cell.picked ? Theme.inkOnPrimary : Theme.ink }
                        Rectangle {   // a dot = something was logged
                            anchors.horizontalCenter: parent.horizontalCenter
                            width: 6; height: 6; radius: 3
                            color: cell.modelData.entries > 0 ? (cell.picked ? Theme.inkOnPrimary : Theme.primary) : "transparent"
                        }
                    }
                    MouseArea { anchors.fill: parent; onClicked: root.day = cell.modelData.iso }
                }
            }
        }
    }

    Txt { width: parent.width; kind: "over"; text: root.dayName + (root.day === App.today ? " · today" : "") }

    Card {
        visible: root.pause !== ""
        accent: "info"
        Txt { width: parent.width; text: "Paused · " + root.pause }
    }

    Card {
        visible: root.entries.length > 0
        padding: Theme.m
        spacing: 0
        Repeater {
            model: root.entries
            ListRow {
                required property var modelData
                required property int index
                divider: index > 0
                title: modelData.title
                subtitle: modelData.meta
                chevron: true
                onClicked: Nav.sheet("EntrySheet", {entryType: modelData.type, entryId: modelData.id, iso: root.day})
            }
        }
    }

    EmptyState {
        visible: root.entries.length === 0
        text: "Nothing logged on " + root.dayName + "."
    }

    footer: PrimaryButton {
        text: "+ ADD TO " + root.dayName.toUpperCase()
        onClicked: Nav.sheet("AddSheet", {iso: root.day})
    }
}
