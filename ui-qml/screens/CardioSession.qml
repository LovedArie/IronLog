import QtQuick

// CP-4 Cardio session: 5 min easy → main → 5 min easy, with intervals when
// they are on. The walk itself lives in CardioVM, so ⌄ (or Back) only closes
// this screen: the walk keeps going and the mini bar reopens it.
//   Nav.open("CardioSession")     // starts today's walk if none is active
AppScreen {
    id: root
    readonly property var st: CardioVM.tick >= 0 ? CardioVM.state() : ({})
    readonly property bool done: st.finished === true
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
    Flow {
        visible: CardioVM.active && !root.done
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
    Card {
        visible: CardioVM.active && !root.done
        Txt { width: parent.width; kind: "timer"; horizontalAlignment: Text.AlignHCenter
              text: App.fmtTime(Math.ceil((root.st.leftMs || 0) / 1000)) }
        Txt { width: parent.width; kind: "label"; muted: true; horizontalAlignment: Text.AlignHCenter
              text: (root.st.partName || "") + " left · " + App.fmtTime(Math.floor((root.st.elapsedMs || 0) / 1000)) + " total"
                    + (root.st.paused ? " · PAUSED" : "") }
    }
    Card {
        visible: CardioVM.active && !root.done && root.iv.on === true
        accent: root.iv.fast ? "alert" : "info"
        Accessible.role: Accessible.StatusBar
        Item {
            width: parent.width; height: 32
            Txt { anchors.left: parent.left; anchors.verticalCenter: parent.verticalCenter; kind: "headline"; text: root.iv.title || "" }
            Txt { anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; kind: "label"; text: (root.iv.n || 1) + " of " + (root.iv.of || 6) }
        }
        Txt { width: parent.width; kind: "label"; muted: true; text: App.fmtTime(Math.ceil((root.iv.leftMs || 0) / 1000)) + " left in this part" }
    }
    Card {
        visible: CardioVM.active && !root.done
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
        Txt { width: parent.width; kind: "label"; text: root.st.coach || "" }
        Txt { visible: root.st.railTip === true; width: parent.width; kind: "caption"; muted: true
              text: "Don't hold the rails — fingertips for balance are fine." }
    }
    Txt { visible: CardioVM.active && !root.done; width: parent.width; kind: "caption"; muted: true
          text: "A beep at each change. − / + change this part only; the next part starts from its plan again." }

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

    footer: [
        PrimaryButton {
            text: !CardioVM.active ? "DO THE TALK TEST · 10′" : root.done ? "SAVE WALK" : root.st.paused ? "▶  RESUME" : "PAUSE"
            onClicked: {
                if (!CardioVM.active) { Nav.replace("TalkTest"); return }
                if (root.done) { root.saveWalk(); return }
                if (root.st.paused) CardioVM.resume(); else CardioVM.pause()
            }
        },
        Btn {
            visible: CardioVM.active
            kind: "text"; fill: true
            text: root.done ? "Don't save" : "Finish"
            onClicked: { if (root.done) { CardioVM.discard(); Nav.shell.popScreen() } else CardioVM.finish() }
        }
    ]
}
