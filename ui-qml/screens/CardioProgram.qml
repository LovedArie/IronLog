import QtQuick

// CP-3 Cardio program: this week's walk and how it grows.
// Opens from You → Programs → Cardio.   Nav.open("CardioProgram")
AppScreen {
    id: root
    page: true                                // keeps the rail on wide windows (UI spec DW-4)
    readonly property var prog: App.rev >= 0 ? CardioVM.program() : ({})
    readonly property var cols: [0.19, 0.14, 0.25, 0.20, 0.22]   // Weeks · Main · Speed · Incline · Change
    title: "Cardio program"
    backAction: () => Nav.shell.popScreen()
    actions: WhyButton { title: "Why this program?"; lines: root.prog.why; source: "Your plan: zone 2 base, one change at a time" }

    // ---- no talk test yet ----
    Card {
        visible: !root.prog.hasBase
        Txt { width: parent.width; kind: "title"; text: "No pace yet" }
        Txt { width: parent.width; kind: "label"; muted: true
              text: "A 10-minute talk test finds your easy pace: you can talk, but not sing. The program is built from it and grows one step every 2 weeks." }
    }

    // ---- the program ----
    Card {
        visible: root.prog.hasBase
        Txt { width: parent.width; kind: "title"; text: root.prog.heading || "" }
        Txt { width: parent.width; kind: "label"; muted: true; text: root.prog.built || "" }
        Txt { width: parent.width; kind: "label"; text: root.prog.weekLine || "" }
    }
    Card {
        id: table
        visible: root.prog.hasBase
        spacing: 0
        Row {
            width: parent.width; height: 32
            Repeater {
                model: ["Weeks", "Main", "Speed", "Incline", "Change"]
                Txt { required property int index; required property string modelData
                      width: (table.width - 2 * Theme.l) * root.cols[index]; height: parent.height; kind: "over"; text: modelData; wrapMode: Text.NoWrap }
            }
        }
        Repeater {
            model: root.prog.rows || []
            Rectangle {
                id: line
                required property var modelData
                readonly property var cells: [(modelData.current ? "▶ " : "") + modelData.weeks, modelData.minutes, modelData.speed, modelData.incline, modelData.change]
                width: parent.width; height: 40; radius: 6
                color: modelData.current ? Theme.tint(Theme.primary, 0.10) : "transparent"
                Accessible.name: (modelData.current ? "This week: " : "") + "weeks " + cells.join(", ")
                Rectangle { visible: !line.modelData.current; width: parent.width; height: 1; color: Theme.surfaceVariant }
                Row {
                    anchors.fill: parent
                    Repeater {
                        model: 5
                        Txt { required property int index
                              width: (table.width - 2 * Theme.l) * root.cols[index]; height: parent.height; kind: "label"; wrapMode: Text.NoWrap
                              font.weight: line.modelData.current ? Font.Bold : Font.Medium
                              text: line.cells[index] }
                    }
                }
            }
        }
        Item { width: 1; height: Theme.s }
        Txt { width: parent.width; kind: "caption"; muted: true; text: root.prog.caption || "" }
    }
    Card {
        visible: root.prog.hasBase
        spacing: 0
        ListRow { divider: false; title: "Next change"; subtitle: "One thing every 2 weeks, never two at once"; value: root.prog.next || "" }
        ListRow { title: "Intervals"; subtitle: "6 × (1 min faster + 2 min easy)"; value: root.prog.intervals || "" }
        ListRow { title: "Jogging"; subtitle: root.prog.jogging || "" }
        ListRow { title: "Redo the talk test"; subtitle: "10 min · finds your easy pace again"; chevron: true; onClicked: Nav.open("TalkTest") }
    }
    Txt { visible: root.prog.hasBase && root.prog.railTip; width: parent.width; kind: "caption"; muted: true
          text: "Don't hold the rails — fingertips for balance are fine." }

    footer: PrimaryButton {
        text: !root.prog.hasBase ? "DO THE TALK TEST · 10′" : CardioVM.active ? "▶  BACK TO YOUR WALK" : root.prog.startText
        onClicked: {
            if (!root.prog.hasBase) { Nav.open("TalkTest"); return }
            CardioVM.start()            // does nothing while a walk is active
            Nav.open("CardioSession")
        }
    }
}
