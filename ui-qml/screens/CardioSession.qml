import QtQuick

// CP-4 Cardio session: 5 min easy → main → 5 min easy, with intervals when
// they are on. The walk itself lives in CardioVM, so ⌄ (or Back) only closes
// this screen: the walk keeps going and the mini bar reopens it.
//   Nav.open("CardioSession")     // starts today's walk if none is active
// On a wide window (from 900 dp) it is a board (UI spec 11, DW-4): the parts
// of the walk · the clock and the coach · speed, incline and the button.
AppScreen {
    id: root
    readonly property var st: CardioVM.tick >= 0 ? CardioVM.state() : ({})
    readonly property bool done: st.finished === true
    readonly property bool walking: CardioVM.active && !done
    readonly property bool wide: walking && width >= 900
    readonly property bool showList: wide && width >= 1240
    bare: wide
    primaryOverride: primaryBtn
    enterPrimary: true                        // Enter = the big button (UI spec DW-6)
    readonly property var iv: st.interval || ({on: false})
    title: !CardioVM.active ? "Cardio" : done ? st.title + " done" : st.title
    subtitle: CardioVM.active && !done ? "Week " + st.week : ""
    showBack: !CardioVM.active
    backAction: () => Nav.shell.popScreen()      // minimise: CardioVM.active stays true
    actions: Btn {
        visible: CardioVM.active
        kind: "text"; text: "⌄ Minimise"
        Accessible.name: "Minimise walk"
        onClicked: root.goBack()
    }
    Component.onCompleted: { if (!CardioVM.active) CardioVM.start(); App.keepScreenOn(true) }
    Component.onDestruction: App.keepScreenOn(false)

    function saveWalk() {
        const text = CardioVM.save()
        Nav.shell.popScreen()
        if (text !== "") Nav.snack(text, "Undo", () => App.undo())
    }

    // ---- no talk test yet: nothing to walk ----
    Card {
        visible: !CardioVM.active
        Txt { width: parent.width; kind: "title"; text: "No pace yet" }
        Txt { width: parent.width; kind: "label"; muted: true; text: "Do the 10-minute talk test first. It sets the pace of your walks." }
    }

    // ---- walking ----
    Portal {
        target: partsSlot; active: root.wide; shown: root.walking && !root.showList
        Flow {
            width: parent.width; spacing: Theme.s
            Repeater {
                model: root.st.parts.length
                Rectangle {
                    required property int index
                    readonly property var part: root.st.parts[index] || ({label: "", now: false})
                    width: pill.implicitWidth + 2 * Theme.m; height: 32; radius: 16
                    color: part.now ? Theme.primary : Theme.surface
                    border.width: 1; border.color: part.now ? Theme.primary : Theme.outline
                    Text { id: pill; anchors.centerIn: parent; text: parent.part.label
                           color: parent.part.now ? Theme.inkOnPrimary : Theme.ink; font.pixelSize: 14; font.weight: Font.Medium }
                }
            }
        }
    }
    Portal {
        target: clockSlot; active: root.wide; shown: root.walking
        Card {
            padding: root.wide ? Theme.xl : Theme.l
            Txt { width: parent.width; kind: "timer"; horizontalAlignment: Text.AlignHCenter
                  font.pixelSize: root.wide ? (board.short_ ? 88 : 128) : 56
                  lineHeight: root.wide ? (board.short_ ? 96 : 136) : 64
                  text: App.fmtTime(Math.ceil((root.st.leftMs || 0) / 1000)) }
            Txt { width: parent.width; kind: root.wide ? "title" : "label"; muted: true; horizontalAlignment: Text.AlignHCenter
                  text: (root.st.partName || "") + " left · " + App.fmtTime(Math.floor((root.st.elapsedMs || 0) / 1000)) + " total"
                        + (root.st.paused ? " · PAUSED" : "") }
        }
        Card {
            visible: root.iv.on === true
            accent: root.iv.fast ? "alert" : "info"
            Accessible.role: Accessible.StatusBar
            Item {
                width: parent.width; height: 32
                Txt { anchors.left: parent.left; anchors.verticalCenter: parent.verticalCenter; kind: "headline"; text: root.iv.title || "" }
                Txt { anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; kind: "label"; text: (root.iv.n || 1) + " of " + (root.iv.of || 6) }
            }
            Txt { width: parent.width; kind: "label"; muted: true; text: App.fmtTime(Math.ceil((root.iv.leftMs || 0) / 1000)) + " left in this part" }
        }
    }
    Portal {
    target: paceSlot; active: root.wide; shown: root.walking
    Card {
        Stepper {
            value: root.st.speedKmh || 0; step: 0.1; from: 0; to: 30; editable: false
            display: App.fmtSpeed(root.st.speedKmh || 0); label: "speed"
            onMoved: v => CardioVM.adjustSpeed(v > value ? 1 : -1)
        }
        Stepper {
            value: root.st.incline || 0; step: 1; from: 0; to: 15; editable: false
            display: (root.st.incline || 0) + " %"; label: "incline"
            onMoved: v => CardioVM.adjustIncline(v > value ? 1 : -1)
        }
        Txt { visible: !root.wide; width: parent.width; kind: "label"; text: root.st.coach || "" }
        Txt { visible: !root.wide && root.st.railTip === true; width: parent.width; kind: "caption"; muted: true
              text: "Don't hold the rails — fingertips for balance are fine." }
    }
    Txt { width: parent.width; kind: "caption"; muted: true
          text: "A beep at each change. − / + change this part only; the next part starts from its plan again." }
    }   // Portal

    // ---- done ----
    Card {
        visible: root.done
        StatRow {
            readonly property var speed: App.fmtSpeed(root.st.mainSpeedKmh || 0).split(" ")
            stats: [{value: root.st.minutes || 0, label: "minutes"}, {value: speed[0], label: speed[1] || ""},
                    {value: root.st.mainIncline || 0, label: "% incline"}]
        }
        Badge { visible: App.gameOn; kind: "xp"; text: "+" + (root.st.xp || 0) + " Stamina XP" }
    }
    Card {
        visible: root.done && root.st.askFeel === true
        Txt { width: parent.width; kind: "title"; text: "How was the pace?" }
        Txt { width: parent.width; kind: "label"; muted: true; text: "Asked in your first 2 weeks. It sets the next walk." }
        ChoiceCard { title: "Too easy"; subtitle: "Next walk a little faster"; selected: root.st.feel === "easy"; onClicked: CardioVM.setFeel("easy") }
        ChoiceCard { title: "About right"; subtitle: "Keep it"; selected: root.st.feel === "right"; onClicked: CardioVM.setFeel("right") }
        ChoiceCard { title: "Too hard"; subtitle: "Next walk a little slower"; selected: root.st.feel === "hard"; onClicked: CardioVM.setFeel("hard") }
    }

    footer: Portal {
        target: primarySlot; active: root.wide
        spacing: Theme.s
        PrimaryButton {
            id: primaryBtn
            text: !CardioVM.active ? "DO THE TALK TEST · 10′" : root.done ? "SAVE WALK" : root.st.paused ? "▶  RESUME" : "PAUSE"
            onClicked: {
                if (!CardioVM.active) { Nav.replace("TalkTest"); return }
                if (root.done) { root.saveWalk(); return }
                if (root.st.paused) CardioVM.resume(); else CardioVM.pause()
            }
        }
        Btn {
            visible: CardioVM.active
            kind: "text"; fill: true
            text: root.done ? "Don't save" : "Finish"
            onClicked: { if (root.done) { CardioVM.discard(); Nav.shell.popScreen() } else CardioVM.finish() }
        }
    }

    // ================= the wide board =================
    FocusReveal { pane: midFlick }
    overlay: Item {
        id: board
        anchors.fill: parent
        readonly property int gap: Theme.paneGap
        readonly property int listW: root.showList ? 280 : 0
        readonly property int doW: Math.min(440, Math.max(380, Math.round(width * 0.3)))
        readonly property bool short_: height < 760

        // ---- left: the parts of the walk ----
        Card {
            visible: root.showList
            width: board.listW
            spacing: 0
            Txt { width: parent.width; kind: "over"; bottomPadding: Theme.s; text: "The walk" }
            Repeater {
                model: root.showList ? root.st.parts.length : 0
                Item {
                    id: li
                    required property int index
                    readonly property var part: root.st.parts[index] || ({label: "", now: false, done: false})
                    // The label starts with its own mark (✓ / ●); the dot shows it here.
                    readonly property string name: String(part.label).replace(/^[✓●] /, "")
                    width: parent.width; height: 48
                    Accessible.name: name + (part.done ? ", done" : part.now ? ", now" : "")
                    Rectangle {
                        visible: li.part.now === true
                        anchors { fill: parent; leftMargin: -Theme.s; rightMargin: -Theme.s }
                        radius: Theme.s; color: Theme.tint(Theme.primary, 0.16)
                    }
                    Rectangle {
                        id: dot
                        width: 28; height: 28; radius: 14
                        anchors.verticalCenter: parent.verticalCenter
                        color: li.part.done ? Theme.tint(Theme.statusOn, 0.22) : li.part.now ? Theme.primary : "transparent"
                        border.width: li.part.done || li.part.now ? 0 : 1; border.color: Theme.outline
                        Text {
                            anchors.centerIn: parent
                            text: li.part.done ? "✓" : String(li.index + 1)
                            color: li.part.done ? Theme.statusOn : li.part.now ? Theme.inkOnPrimary : Theme.inkMuted
                            font.pixelSize: 13; font.bold: true
                        }
                    }
                    Txt {
                        anchors { left: dot.right; leftMargin: Theme.m; right: parent.right; verticalCenter: parent.verticalCenter }
                        elide: Text.ElideRight; wrapMode: Text.NoWrap
                        muted: li.part.done === true
                        font.weight: li.part.now ? Font.DemiBold : Font.Normal
                        text: li.name
                    }
                }
            }
        }

        // ---- middle: the clock, the interval, the coach ----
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
                Item { id: partsSlot; visible: !root.showList; width: parent.width; height: childrenRect.height }
                Item { id: clockSlot; width: parent.width; height: childrenRect.height }
                Card {
                    visible: root.wide && (root.st.coach || "") !== ""
                    Txt { kind: "over"; text: "Coach" }
                    Txt { width: parent.width; kind: "title"; font.weight: Font.Normal; text: root.st.coach || "" }
                    Txt { visible: root.st.railTip === true; width: parent.width; kind: "label"; muted: true
                          text: "Don't hold the rails — fingertips for balance are fine." }
                }
            }
        }

        // ---- right: speed, incline, the button ----
        Column {
            width: board.doW
            anchors { right: parent.right; top: parent.top }
            spacing: Theme.m
            Item { id: paceSlot; width: parent.width; height: childrenRect.height }
            Item { id: primarySlot; width: parent.width; height: childrenRect.height }
        }
    }
}
