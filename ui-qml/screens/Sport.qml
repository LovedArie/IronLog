import QtQuick

// CP-6 Sport profile (F28): pick the sport and its usual days; see the moving
// warm-up and what covers the sport's weak spots. Changes apply at once.
//   Nav.open("Sport")
AppScreen {
    id: root
    page: true                                // keeps the rail on wide windows (UI spec DW-4)
    property string sportId: { App.watch(App.rev); return CoachVM.sportId() }
    property var profile: { App.watch(App.rev); return CoachVM.sportProfile() }
    property var sports: { App.watch(App.rev); return CoachVM.sports() }
    property var days: { App.watch(App.rev); return CoachVM.sportDays() }
    readonly property bool picked: sportId !== ""

    title: "Sport"
    backAction: () => Nav.shell.popScreen()
    actions: WhyButton {
        title: "Why tell the app your sport?"
        lines: ["Sport days are protected: no hard leg session within 24 h before one.",
                "You get a moving warm-up for before play.",
                "The sport's weak spots get covered by add-on stretches and prehab.",
                "Sport hours count towards your weekly cardio."]
        source: "Your plan · sport profile (ADR-030)"
    }

    Flow {
        width: parent.width; spacing: Theme.s
        Repeater {
            model: root.sports
            Chip {
                required property var modelData
                text: modelData.name
                checked: modelData.id === root.sportId
                onClicked: CoachVM.setSport(modelData.id)
            }
        }
    }
    Txt {
        visible: !root.picked
        width: parent.width; kind: "label"; muted: true
        text: "No sport. Pick one to protect its days and get its warm-up."
    }

    Txt { visible: root.picked; kind: "over"; text: "Usual days" }
    Flow {
        visible: root.picked
        width: parent.width; spacing: Theme.s
        Repeater {
            model: root.days
            Chip {
                required property var modelData
                compact: true
                implicitWidth: 52
                text: modelData.label
                checked: modelData.on
                onClicked: CoachVM.toggleSportDay(modelData.index)
            }
        }
    }
    Txt {
        visible: root.picked
        width: parent.width; kind: "label"; muted: true
        text: root.days.some(d => d.on) ? "No hard leg session within 24 h before a sport day."
                                         : "No days picked: not playing right now. Stretches and prehab still cover the sport; pick days when you play again."
    }

    Card {
        visible: root.picked
        spacing: 0
        Item {
            width: parent.width; height: warmWhy.height
            Txt { kind: "over"; text: "Before play · moving warm-up"; anchors.verticalCenter: parent.verticalCenter }
            WhyButton {
                id: warmWhy
                anchors.right: parent.right
                title: "Why a moving warm-up?"
                lines: ["RAMP: Raise, Activate, Mobilise, Potentiate — about 10 minutes.",
                        "Moving drills make you faster and safer on court.",
                        "Long static holds right before play can cost a little power.",
                        "Static stretches belong after the game or in the morning."]
                source: "Your plan · warm-up rules (P8)"
            }
        }
        Repeater {
            model: root.profile.warmup || []
            Item {
                id: ramp
                required property var modelData
                required property int index
                width: parent.width; height: Theme.tap + Theme.s
                Rectangle { visible: ramp.index > 0; width: parent.width; height: 1; color: Theme.surfaceVariant }
                Rectangle {
                    id: letter
                    width: 44; height: 44; radius: 10
                    anchors.verticalCenter: parent.verticalCenter
                    color: Theme.surfaceVariant
                    Text { anchors.centerIn: parent; text: ramp.modelData.letter; color: Theme.ink; font.pixelSize: 18; font.bold: true }
                }
                Txt {
                    anchors { left: letter.right; leftMargin: Theme.m; right: mins.left; rightMargin: Theme.s; verticalCenter: parent.verticalCenter }
                    kind: "label"; text: ramp.modelData.name
                    maximumLineCount: 2; elide: Text.ElideRight
                }
                Txt { id: mins; kind: "label"; text: ramp.modelData.minutes + "′"; anchors { right: parent.right; verticalCenter: parent.verticalCenter } }
            }
        }
        Txt {
            width: parent.width; kind: "caption"; muted: true; rich: true
            topPadding: Theme.s
            text: "Train now → <b>Before my sport</b>. No static holds before play."
        }
    }

    Card {
        visible: root.picked
        spacing: 0
        Txt { width: parent.width; kind: "over"; text: "Weak spots and what covers them" }
        Txt {
            visible: root.profile.written !== true
            width: parent.width; kind: "label"; muted: true; topPadding: Theme.s
            text: root.profile.unwrittenText || ""
        }
        Repeater {
            model: root.profile.weakSpots || []
            Column {
                id: weak
                required property var modelData
                required property int index
                width: parent.width
                topPadding: Theme.s; bottomPadding: Theme.s
                Rectangle { visible: weak.index > 0; width: parent.width; height: 1; color: Theme.surfaceVariant; y: 0 }
                Txt { width: parent.width; font.weight: Font.DemiBold; text: weak.modelData.spot }
                Txt { width: parent.width; kind: "label"; muted: true; text: weak.modelData.covers }
            }
        }
    }
}
