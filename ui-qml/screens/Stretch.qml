import QtQuick

// ST-1 stretch player + ST-2 done and reach test (F24).
//   Nav.open("Stretch", {routine: "morning"})     morning | addons | cooldown
// The timing lives in StretchVM (stored end times, G10); this screen shows it.
// On a wide window (from 900 dp) it is a board (UI spec 11, DW-4): the
// routine's stretches · the picture and the how-to · the timer and the button.
AppScreen {
    id: root
    readonly property bool wide: !done && StretchVM.active && width >= 900
    readonly property bool showList: wide && width >= 1240
    readonly property var all: StretchVM.index + StretchVM.doneCount >= 0 ? StretchVM.list() : []
    bare: wide
    primaryOverride: primaryBtn
    enterPrimary: true                        // Enter = the big button (UI spec DW-6)
    property string routine: "morning"
    readonly property bool done: StretchVM.phase === "done"
    readonly property var cur: StretchVM.stretch
    readonly property bool repBased: StretchVM.phase === "reps"

    title: StretchVM.title
    closeIcon: true
    backAction: () => root.leave(StretchVM.stop())
    actions: Txt {
        kind: "label"; muted: true
        text: (root.done ? StretchVM.count : StretchVM.index + 1) + " of " + StretchVM.count
    }

    function leave(message) {
        App.keepScreenOn(false)
        Nav.shell.popScreen()
        if (message !== "") Nav.snack(message)
    }

    Component.onCompleted: {
        if (!StretchVM.active || StretchVM.routineId !== routine) {
            if (!StretchVM.start(routine)) { Nav.shell.popScreen(); Nav.snack("No stretches in this routine"); return }
        }
        App.keepScreenOn(true)                       // G9
    }
    Connections {
        target: StretchVM
        function onCue() { App.beep(); App.haptic() }   // the sound and vibration switches apply (G17)
    }

    // ---------------------------------------------------------- ST-1 ----
    Bar {
        visible: !root.done && !root.wide
        value: StretchVM.count > 0 ? StretchVM.index / StretchVM.count : 0
    }
    Portal {
        target: howSlot; active: root.wide; shown: !root.done
        Card {
            HowImage {
                visible: (root.cur.picture || "") !== ""
                width: root.wide ? Math.min(parent.width, board.short_ ? 420 : 720) : parent.width
                anchors.horizontalCenter: parent.horizontalCenter
                stretchKey: root.cur.picture || ""
                fallbackText: root.cur.name || ""
            }
            Item {
                visible: !root.wide
                width: parent.width; height: Math.max(area.implicitHeight, tight.height)
                Txt { id: area; kind: "over"; text: root.cur.area || ""; anchors.verticalCenter: parent.verticalCenter }
                Badge { id: tight; visible: root.cur.tight === true; kind: "new"; text: "TIGHT SPOT"; anchors.right: parent.right }
            }
            Txt { visible: !root.wide; width: parent.width; kind: "title"; text: root.cur.name || "" }
            Txt { width: parent.width; muted: !root.wide; kind: root.wide ? "title" : "body"; font.weight: Font.Normal; text: root.cur.how || "" }
            Txt { width: parent.width; kind: "label"; color: Theme.statusBelow; text: root.cur.cue || ""; visible: text !== "" }
        }
    }
    Portal {
    target: ringSlot; active: root.wide; shown: !root.done
    Card {
        RingTimer {
            visible: !root.repBased
            anchors.horizontalCenter: parent.horizontalCenter
            width: root.wide && !board.short_ ? 260 : 220; height: width
            progress: StretchVM.progress
            text: StretchVM.bigText
            caption: StretchVM.paused ? "Paused" : ""
            ringColor: StretchVM.phase === "hold" ? Theme.primary : Theme.outline
        }
        Item { visible: root.repBased; width: 1; height: Theme.l }
        Txt {
            visible: root.repBased
            width: parent.width; kind: "number"; horizontalAlignment: Text.AlignHCenter
            text: root.cur.reps || ""
        }
        Item { visible: root.repBased; width: 1; height: Theme.l }
        Txt {
            visible: !root.repBased
            width: parent.width; kind: "title"; horizontalAlignment: Text.AlignHCenter
            text: StretchVM.sideLabel
        }
        Txt { width: parent.width; kind: "label"; muted: true; horizontalAlignment: Text.AlignHCenter; text: StretchVM.detail }
        Row {
            visible: !root.repBased
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: Theme.s
            Btn { text: "−15 s"; Accessible.name: "Hold 15 seconds less"; onClicked: root.say(StretchVM.adjust(-15)) }
            Btn { text: "+15 s"; Accessible.name: "Hold 15 seconds more"; onClicked: root.say(StretchVM.adjust(15)) }
            Btn { kind: "text"; text: "Skip ›"; onClicked: StretchVM.skip() }
        }
        Txt {
            width: parent.width; kind: "caption"; muted: true; horizontalAlignment: Text.AlignHCenter
            text: "Mild tension, never pain · beep + buzz to switch sides"
        }
    }
    Txt {
        visible: StretchVM.nextName !== ""
        width: parent.width; kind: "label"; muted: true
        horizontalAlignment: root.wide ? Text.AlignHCenter : Text.AlignLeft
        text: "Next: " + StretchVM.nextName
    }
    }   // Portal
    function say(message) { if (message !== "") Nav.snack(message) }

    // ---------------------------------------------------------- ST-2 ----
    Card {
        visible: root.done
        Txt { width: parent.width; kind: "title"; horizontalAlignment: Text.AlignHCenter; text: StretchVM.title + " done" }
        Txt {
            width: parent.width; muted: true; rich: true; horizontalAlignment: Text.AlignHCenter
            text: StretchVM.minutes + " min · " + StretchVM.doneCount + " of " + StretchVM.count + " stretches"
                  + (App.gameOn && StretchVM.doneCount > 0 ? " · <b>+" + StretchVM.xp + " Mobility XP</b>" : "")
        }
    }
    Card {
        visible: root.done && StretchVM.reachOffered
        Item {
            width: parent.width; height: why.height
            Txt { kind: "over"; text: "Weekly reach test"; anchors.verticalCenter: parent.verticalCenter }
            WhyButton {
                id: why
                anchors.right: parent.right
                title: "Why a reach test?"
                lines: ["It is the towel stretch position: one hand over the shoulder, one up the back.",
                        "The gap between your hands is a simple number for shoulder mobility.",
                        "Once a week is enough: mobility changes slowly.",
                        "Lower is better. It shows on Progress → Body."]
                source: "Your plan · daily stretch (ADR-028)"
            }
        }
        Txt {
            width: parent.width; kind: "label"; muted: true
            text: "After the towel stretch: the gap between your hands behind your back. "
                  + (StretchVM.lastRight >= 0 ? "Filled in from last week — adjust if it changed." : "Measure it once; next week it is filled in.")
        }
        Repeater {
            model: [{key: "right", label: "Right hand on top"}, {key: "left", label: "Left hand on top"}]
            Column {
                id: reachRow
                required property var modelData
                readonly property int value: modelData.key === "right" ? StretchVM.reachRight : StretchVM.reachLeft
                readonly property int last: modelData.key === "right" ? StretchVM.lastRight : StretchVM.lastLeft
                width: parent.width
                spacing: Theme.xs
                opacity: StretchVM.reachSkip ? 0.4 : 1
                Txt { width: parent.width; font.weight: Font.DemiBold; text: reachRow.modelData.label }
                Stepper {
                    value: reachRow.value; step: 1; from: 0; to: 40
                    display: reachRow.value === 0 ? "Touching" : reachRow.value + " cm"
                    label: reachRow.last >= 0 ? "last week " + reachRow.last + " cm" : ""
                    Accessible.name: reachRow.modelData.label + ", gap in centimetres"
                    onMoved: v => StretchVM.setReach(reachRow.modelData.key, Math.round(v))
                }
            }
        }
        Btn {
            kind: "text"
            text: StretchVM.reachSkip ? "✓ Skipping this week" : "Skip the test this week"
            onClicked: StretchVM.reachSkip = !StretchVM.reachSkip
        }
    }

    footer: Portal {
    target: primarySlot; active: root.wide
    PrimaryButton {
        id: primaryBtn
        text: root.done ? "SAVE" : root.repBased ? "DONE  ›"
            : StretchVM.phase === "ready" ? "START" : StretchVM.paused ? "RESUME" : "PAUSE"
        onClicked: {
            if (root.done) root.leave(StretchVM.save())
            else if (root.repBased) StretchVM.doneReps()
            else if (StretchVM.phase === "ready") StretchVM.begin()
            else if (StretchVM.paused) StretchVM.resume()
            else StretchVM.pause()
        }
    }
    }

    // ================= the wide board =================
    FocusReveal { pane: listFlick }
    FocusReveal { pane: midFlick }
    overlay: Item {
        id: board
        anchors.fill: parent
        readonly property int gap: Theme.paneGap
        readonly property int listW: root.showList ? 280 : 0
        readonly property int doW: Math.min(440, Math.max(380, Math.round(width * 0.3)))
        readonly property bool short_: height < 760

        // ---- left: the routine ----
        Flickable {
            id: listFlick
            visible: root.showList
            width: board.listW
            anchors { top: parent.top; bottom: parent.bottom }
            contentHeight: listCard.height + Theme.xl
            interactive: contentHeight > height
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            Card {
                id: listCard
                width: listFlick.width
                spacing: 0
                Txt { width: parent.width; kind: "over"; bottomPadding: Theme.s; elide: Text.ElideRight; wrapMode: Text.NoWrap; text: StretchVM.title }
                Repeater {
                    model: root.showList ? root.all : []
                    Item {
                        id: li
                        required property var modelData
                        required property int index
                        readonly property bool current: index === StretchVM.index
                        readonly property bool past: index < StretchVM.index
                        width: parent.width; height: 48
                        Accessible.name: modelData.name + (modelData.done ? ", done" : current ? ", current" : "")
                        Rectangle {
                            visible: li.current
                            anchors { fill: parent; leftMargin: -Theme.s; rightMargin: -Theme.s }
                            radius: Theme.s; color: Theme.tint(Theme.primary, 0.16)
                        }
                        Rectangle {
                            id: dot
                            width: 28; height: 28; radius: 14
                            anchors.verticalCenter: parent.verticalCenter
                            color: li.modelData.done ? Theme.tint(Theme.statusOn, 0.22) : li.current ? Theme.primary : "transparent"
                            border.width: li.modelData.done || li.current ? 0 : 1; border.color: Theme.outline
                            Text {
                                anchors.centerIn: parent
                                text: li.modelData.done ? "✓" : li.past ? "–" : String(li.index + 1)
                                color: li.modelData.done ? Theme.statusOn : li.current ? Theme.inkOnPrimary : Theme.inkMuted
                                font.pixelSize: 13; font.bold: true
                            }
                        }
                        Txt {
                            anchors { left: dot.right; leftMargin: Theme.m; right: parent.right; verticalCenter: parent.verticalCenter }
                            elide: Text.ElideRight; wrapMode: Text.NoWrap
                            muted: !li.current && (li.modelData.done || li.past)
                            font.weight: li.current ? Font.DemiBold : Font.Normal
                            text: li.modelData.name
                        }
                    }
                }
            }
        }

        // ---- middle: which stretch, how it looks, how to do it ----
        Flickable {
            id: midFlick
            x: board.listW + (root.showList ? board.gap : 0)
            width: Math.max(0, board.width - x - board.gap - board.doW)
            anchors { top: parent.top; bottom: parent.bottom }
            contentHeight: midCol.height + Theme.xl
            interactive: contentHeight > height
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            Column {
                id: midCol
                width: midFlick.width
                spacing: Theme.m
                Bar { visible: !root.showList; value: StretchVM.count > 0 ? StretchVM.index / StretchVM.count : 0 }
                Column {
                    width: parent.width
                    Item {
                        width: parent.width; height: Theme.xl
                        Txt { kind: "over"; text: root.cur.area || ""; anchors.verticalCenter: parent.verticalCenter }
                        Badge { visible: root.cur.tight === true; kind: "new"; text: "TIGHT SPOT"; anchors { right: parent.right; verticalCenter: parent.verticalCenter } }
                    }
                    Txt { width: parent.width; kind: "display"; text: root.cur.name || "" }
                }
                Item { id: howSlot; width: parent.width; height: childrenRect.height }
            }
        }

        // ---- right: the timer and the button ----
        Column {
            width: board.doW
            anchors { right: parent.right; top: parent.top }
            spacing: Theme.m
            Item { id: ringSlot; width: parent.width; height: childrenRect.height }
            Item { id: primarySlot; width: parent.width; height: childrenRect.height }
        }
    }
}
