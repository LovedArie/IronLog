import QtQuick

// AC-2 Join with an invite — make a new account. The server admin gives the
// invite code. Password rules: arc42 §8.8 (15 characters or more, no
// "must contain a symbol", checked against a list of leaked passwords here
// on the phone).
//
//   Nav.open("Join")                      from Settings → Account
//   Nav.open("Join", { firstRun: true })  from the first-run welcome
AppScreen {
    id: root
    property bool firstRun: false
    property string error: ""
    property int waitLeft: 0
    property bool editServer: false
    readonly property string passProblem: SyncVM.passwordProblem(pass.text)
    readonly property string userProblem: SyncVM.usernameProblem(user.text)
    readonly property bool match: pass.text !== "" && pass.text === again.text
    readonly property bool ready: invite.text.trim() !== "" && user.text.trim().length >= 3 && userProblem === ""
                                  && passProblem === "" && match && server.text.trim() !== ""
    title: "Join IronLog"

    function submit() {
        if (!ready || SyncVM.busy || waitLeft > 0) return
        error = ""
        SyncVM.join(server.text, invite.text, user.text, pass.text)
    }

    Connections {
        target: SyncVM
        function onAuthDone(code, waitSeconds, joined) {
            if (!joined) return
            if (code === "") {
                if (root.firstRun) Nav.back(); else Nav.replace("Account")
                Nav.snack("Signed in. Your log will sync.")
                return
            }
            root.error = SyncVM.errorText(code)
            root.flickable.contentY = 0      // the message is at the top
            if (code === "wait") root.waitLeft = waitSeconds
        }
    }
    Timer { interval: 1000; repeat: true; running: root.waitLeft > 0; onTriggered: root.waitLeft -= 1 }

    Card {
        visible: root.error !== ""
        accent: "alert"
        Accessible.role: Accessible.AlertMessage
        Txt { width: parent.width; color: Theme.danger; font.weight: Font.DemiBold; text: "▲ " + root.error }
    }

    Txt { width: parent.width; kind: "label"; muted: true; text: "Ask the server admin for an invite code." }
    Field {
        id: invite; label: "Invite code"
        input.font.family: "monospace"; input.font.capitalization: Font.AllUppercase
        input.inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhPreferUppercase
        onAccepted: user.input.forceActiveFocus()
    }
    Field {
        id: user; label: "Username"
        hint: root.userProblem !== "" ? root.userProblem : "Lowercase letters, numbers, - and _"
        bad: root.userProblem.startsWith("▲")
        input.inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
        onAccepted: pass.input.forceActiveFocus()
    }
    Field {
        id: pass; label: "Password"; password: true
        hint: root.passProblem !== "" ? root.passProblem : "✓ " + pass.text.length + " characters"
        bad: root.passProblem.startsWith("▲")
        onAccepted: again.input.forceActiveFocus()
    }
    Field {
        id: again; label: "Confirm password"; password: true
        hint: again.text === "" ? "" : root.match ? "✓ Match" : "Doesn't match yet"
        onAccepted: root.submit()
    }

    Card {
        padding: Theme.m; spacing: 0
        ListRow {
            divider: false; title: "Server"
            value: root.editServer ? "" : (server.text === "" ? "Tap to set" : server.text.replace(/^https:\/\//, ""))
            chevron: !root.editServer
            onClicked: { root.editServer = true; server.input.forceActiveFocus() }
        }
        Field {
            id: server
            visible: root.editServer || text === ""
            // Filled ONCE. A binding here ran again on every sync state change
            // (tapping the button is one) and wiped the address just typed.
            Component.onCompleted: text = SyncVM.suggestedServer
            placeholder: "ironlog.example.com"
            hint: "The address of your IronLog server."
            input.inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
        }
    }

    Card {
        accent: "info"
        Txt {
            width: parent.width
            text: "Length matters more than symbols. A sentence you remember is a good password. It is never sent: only a key made from it."
        }
        Txt {
            width: parent.width; kind: "label"; muted: true
            text: "What you logged on this device so far uploads on the first sync."
        }
    }

    footer: [
        PrimaryButton {
            enabled: root.ready && !SyncVM.busy && root.waitLeft === 0
            text: root.waitLeft > 0 ? "WAIT A MINUTE (" + root.waitLeft + ")" : SyncVM.busy ? "JOINING…" : "JOIN"
            onClicked: root.submit()
        },
        Btn { fill: true; kind: "text"; text: "I already have an account"; onClicked: Nav.replace("SignIn", { firstRun: root.firstRun }) }
    ]
}
