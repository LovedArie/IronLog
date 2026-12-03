import QtQuick

// SS-4 Finish sheet. Finishing early is fine: no warning words.
// Discard asks once more, because it removes the logged sets.
Sheet {
    id: root
    title: "Finish session?"
    readonly property var v: SessionVM.rev >= 0 ? SessionVM.view() : ({})
    property bool sure: false                  // Discard was tapped once

    Txt {
        width: parent.width
        text: (root.v.setsLogged || 0) + " of " + (root.v.setsTotal || 0) + " sets logged."
    }
    Txt {
        width: parent.width; kind: "label"; muted: true
        visible: root.sure
        text: "Discard removes this session and its " + (root.v.setsLogged || 0) + " logged sets. Tap again to discard."
    }

    footer: [
        PrimaryButton {
            text: "FINISH"
            onClicked: {
                const id = SessionVM.finish()
                if (id === "") {
                    Nav.home(0)
                    Nav.snack("Nothing was logged, so nothing was saved.")
                } else {
                    Nav.replace("Review", {sessionId: id})
                    root.close()
                }
            }
        },
        Btn { kind: "text"; fill: true; text: "Keep going"; onClicked: root.close() },
        Btn {
            kind: "danger"; fill: true
            text: root.sure ? "Yes, discard it" : "Discard session"
            onClicked: {
                if (!root.sure) { root.sure = true; return }
                SessionVM.discard()
                Nav.home(0)
                Nav.snack("Session discarded")
            }
        }
    ]
}
