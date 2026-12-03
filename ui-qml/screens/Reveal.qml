import QtQuick

// SS-7 Reveal: what the session earned (game on only). One short "pop",
// never auto-closes; with Reduce motion it is a static card.
AppScreen {
    id: root
    showBack: false
    property string sessionId: ""
    // Asked once: reveal() may also save what was earned.
    property var r: ({})
    readonly property bool quest: r.questComplete === true
    backAction: function() { Nav.home(0) }
    Component.onCompleted: {
        if (typeof GameVM !== "undefined") r = GameVM.reveal(sessionId) || {}
        if (!Theme.reduceMotion) pop.start()
    }

    Item {
        width: parent.width
        height: Math.max(body.implicitHeight, root.flickable.height - Theme.xl)
        MouseArea { anchors.fill: parent; onClicked: Nav.home(0) }   // tap anywhere to close
        Column {
            id: body
            width: parent.width
            anchors.verticalCenter: parent.verticalCenter
            spacing: Theme.m
            Txt { width: parent.width; horizontalAlignment: Text.AlignHCenter; kind: "over"; text: root.quest ? "Quest complete" : "Session saved" }
            Txt {
                id: mark
                width: parent.width; horizontalAlignment: Text.AlignHCenter; kind: "display"
                text: root.quest ? "🏆" : "✓"
                color: Theme.statusOn
                NumberAnimation { id: pop; target: mark; property: "scale"; from: 0.4; to: 1; duration: 400; easing.type: Easing.OutBack }
            }
            Txt {
                width: parent.width; horizontalAlignment: Text.AlignHCenter; kind: "display"
                visible: root.r.total !== undefined
                text: "+" + (root.r.total || 0) + " XP"
            }
            Txt {
                width: parent.width; horizontalAlignment: Text.AlignHCenter; kind: "title"
                visible: root.quest && root.r.tokenEarned === true
                text: "+1 rest token ◆"
            }
            Txt {
                width: parent.width; horizontalAlignment: Text.AlignHCenter; muted: true
                visible: root.quest && (root.r.reward || "") !== ""
                text: "Your reward: " + (root.r.reward || "")
            }
            Repeater {
                model: root.r.skills || []
                Column {
                    required property var modelData
                    width: Math.min(parent.width, 320)
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: Theme.xs
                    Item {
                        width: parent.width; height: name.height
                        Txt {
                            id: name
                            kind: "label"; font.weight: Font.DemiBold
                            text: modelData.skill + (modelData.levelAfter > modelData.levelBefore
                                  ? "  L" + modelData.levelBefore + " → L" + modelData.levelAfter : "")
                        }
                        Txt { anchors.right: parent.right; kind: "label"; muted: true; text: "+" + modelData.gained + " XP" }
                    }
                    Bar { kind: "xp"; value: modelData.levelAfter > modelData.levelBefore ? 1 : 0.5; visible: modelData.levelAfter > modelData.levelBefore }
                }
            }
            Repeater {
                model: root.r.prs || []
                Row {
                    required property string modelData
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: Theme.s
                    Badge { kind: "pr"; text: "PR"; anchors.verticalCenter: parent.verticalCenter }
                    Txt { kind: "label"; text: modelData }
                }
            }
            Txt { width: parent.width; horizontalAlignment: Text.AlignHCenter; kind: "caption"; muted: true; text: "or tap anywhere to close" }
        }
    }

    footer: PrimaryButton { text: "NICE"; onClicked: Nav.home(0) }
}
