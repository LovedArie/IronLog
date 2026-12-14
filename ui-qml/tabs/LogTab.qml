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

    // Wide window: the list on the left, the picked entry on the right (DW-3).
    // The first entry of the day is picked by itself.
    panes: true
    property string pickedKey: ""
    function keyOf(e) { return e.type + ":" + e.id }
    readonly property var picked: {
        for (let i = 0; i < entries.length; ++i) if (keyOf(entries[i]) === pickedKey) return entries[i]
        return entries.length > 0 ? entries[0] : null
    }

    // ← → : the day before, the day after (UI spec 11, DW-6).
    function stepDay(by) {
        let at = -1
        for (let i = 0; i < days.length; ++i) if (days[i].iso === root.day) at = i
        const to = at + by
        if (at < 0 || to < 0 || to >= days.length) return
        root.day = days[to].iso
        const x = to * (48 + Theme.xs)          // keep the picked day on the strip
        if (x < strip.contentX) strip.contentX = x
        else if (x + 48 > strip.contentX + strip.width) strip.contentX = x + 48 - strip.width
    }
    readonly property bool _front: visible && Nav.depth === 0 && Nav.shell !== null && Nav.shell.sheets.length === 0
    Shortcut { sequence: "Left"; enabled: root._front; onActivated: root.stepDay(-1) }
    Shortcut { sequence: "Right"; enabled: root._front; onActivated: root.stepDay(1) }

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
                    Hit { onClicked: root.day = cell.modelData.iso }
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
                selected: root.twoPane && root.picked !== null && root.keyOf(root.picked) === root.keyOf(modelData)
                onClicked: {
                    if (root.twoPane) root.pickedKey = root.keyOf(modelData)
                    else Nav.sheet("EntrySheet", {entryType: modelData.type, entryId: modelData.id, iso: root.day})
                }
                // ↑ ↓ move the selection with the focus.
                onActiveFocusChanged: if (activeFocus && root.twoPane && Nav.keyboardNav) root.pickedKey = root.keyOf(modelData)
            }
        }
    }

    SidePane {
        screen: root
        shown: root.twoPane
        Card {
            visible: root.picked !== null
            Txt { width: parent.width; kind: "title"; text: root.picked ? root.picked.title : "" }
            EntryDetail {
                entryType: root.picked ? root.picked.type : "session"
                entryId: root.picked ? root.picked.id : ""
                iso: root.day
            }
        }
        Txt {
            visible: root.picked === null
            width: parent.width; topPadding: Theme.l; muted: true
            text: "Pick an entry to see its sets."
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
