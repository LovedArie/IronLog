import QtQuick

// AC-2 Join with an invite — make a new account (F15, F17).
//   Nav.open("Join")                                        from Account & sync
//   Nav.open("Join", {fromFirstRun: true, onDone: fn})      from first run; fn(onboarded)
//
// Password rules (arc42 §8.8, NIST SP 800-63B-4): 15+ characters, no
// "must contain a symbol", checked against a list of leaked passwords ON
// the phone — the password never reaches the server, so it can't check.
AppScreen {
    id: root
    property bool fromFirstRun: false
    property var onDone: null
    property string error: ""
    property bool editServer: AccountVM.serverUrl === ""
    property bool waitingForSync: false
    title: "Join IronLog"

    readonly property var pw: AccountVM.passwordHint(pass.text, user.text)
    readonly property var name: AccountVM.usernameHint(user.text)
    readonly property bool matches: confirm.text !== "" && confirm.text === pass.text
    readonly property bool complete: invite.text.trim() !== "" && name.ok && pw.ok && matches && server.text.trim() !== ""

    function hostOf(url) { return url.replace(/^https?:\/\//, "") }
    function submit() {
        if (!complete || AccountVM.busy) return
        error = ""
        AccountVM.join(server.text, invite.text, user.text, pass.text)
    }
    function finish() {
        waitingForSync = false
        Nav.snack("Signed in. Your log will sync.")
        const done = onDone
        Nav.back()
        if (done) done(App.onboarded)
    }

    Connections {
        target: AccountVM
        function onAccountDone(code, retryAfter, message) {
            if (code === "") { root.waitingForSync = true; return }
            root.error = message
        }
        function onSynced(ok, note) { if (root.waitingForSync) root.finish() }
    }

    Card {
        accent: "alert"
        visible: root.error !== ""
        Txt { width: parent.width; color: Theme.danger; font.weight: Font.DemiBold; text: "▲ " + root.error }
    }

    Txt { width: parent.width; kind: "label"; muted: true; text: "Ask the server admin for an invite code." }

    Field {
        id: invite
        label: "Invite code"
        code: true
        hints: Qt.ImhUppercaseOnly | Qt.ImhNoPredictiveText
    }
    Field {
        id: user
        label: "Username"
        hint: root.name.text
        bad: root.name.bad
        hints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText | Qt.ImhPreferLowercase
    }
    Field {
        id: pass
        label: "Password"
        password: true
        hint: root.pw.text
        bad: root.pw.bad
    }
    Field {
        id: confirm
        label: "Confirm password"
        password: true
        hint: confirm.text === "" ? "" : root.matches ? "✓ Match" : "▲ Doesn't match yet"
        bad: confirm.text !== "" && !root.matches && confirm.text.length >= pass.text.length
        onAccepted: root.submit()
    }

    Card {
        padding: Theme.m; spacing: 0
        visible: !root.editServer
        ListRow {
            divider: false
            title: "Server"
            value: root.hostOf(AccountVM.serverUrl)
            chevron: true
            onClicked: root.editServer = true
        }
    }
    Field {
        id: server
        visible: root.editServer
        label: "Server"
        placeholder: "ironlog.example.com"
        text: AccountVM.serverUrl
        hints: Qt.ImhUrlCharactersOnly | Qt.ImhNoAutoUppercase
    }

    Card {
        accent: "info"
        Txt {
            width: parent.width
            text: "Length matters more than symbols: a few random words work well. Your password also locks your progress photos later, so keep it in a password manager."
        }
    }
    Txt {
        width: parent.width; kind: "caption"; muted: true
        visible: AccountVM.busy
        text: "Making your key from the password — a few seconds…"
    }

    footer: [
        PrimaryButton {
            text: AccountVM.busy || root.waitingForSync ? "JOINING…" : "JOIN"
            enabled: root.complete && !AccountVM.busy && !root.waitingForSync
            onClicked: root.submit()
        },
        Btn {
            fill: true; kind: "text"; text: "I already have an account"
            onClicked: Nav.replace("SignIn", {fromFirstRun: root.fromFirstRun, onDone: root.onDone})
        }
    ]
}
