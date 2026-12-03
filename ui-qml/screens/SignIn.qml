import QtQuick

// AC-1 Sign in — get into an existing account on this device.
//   Nav.open("SignIn")                                        from Account & sync
//   Nav.open("SignIn", {fromFirstRun: true, onDone: fn})      from first run; fn(onboarded)
//
// The password is turned into a key ON the phone (a few seconds), and only
// the key is sent. The first sync starts right after; on first run the screen
// waits for it, because the account's profile decides whether set-up ends.
AppScreen {
    id: root
    property bool fromFirstRun: false
    property var onDone: null
    property string error: ""
    property int waitLeft: 0              // login brake countdown, seconds
    property bool editServer: AccountVM.serverUrl === ""
    property bool waitingForSync: false
    title: "Sign in"

    readonly property bool complete: user.text.trim() !== "" && pass.text !== "" && server.text.trim() !== ""

    function hostOf(url) { return url.replace(/^https?:\/\//, "") }
    function submit() {
        if (!complete || AccountVM.busy || waitLeft > 0) return
        error = ""
        AccountVM.signIn(server.text, user.text, pass.text)
    }
    function finish(syncedOk) {
        waitingForSync = false
        // Snack first, then leave (the prototype lost snacks the other way round).
        Nav.snack(syncedOk ? "Signed in. Your log and settings synced." : "Signed in. Sync finishes when you're online.")
        const done = onDone
        Nav.back()
        if (done) done(App.onboarded)
    }

    Timer { interval: 1000; repeat: true; running: root.waitLeft > 0; onTriggered: root.waitLeft -= 1 }

    Connections {
        target: AccountVM
        function onAccountDone(code, retryAfter, message) {
            if (code === "") { root.waitingForSync = true; return }
            root.error = message
            if (code === "wrong") pass.text = ""
            if (code === "brake") root.waitLeft = retryAfter
        }
        function onSynced(ok, note) { if (root.waitingForSync) root.finish(ok) }
    }

    Card {
        accent: "alert"
        visible: root.error !== ""
        Txt { width: parent.width; color: Theme.danger; font.weight: Font.DemiBold; text: "▲ " + root.error }
    }

    Field {
        id: user
        label: "Username"
        text: AccountVM.user
        hints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText | Qt.ImhPreferLowercase
        onAccepted: pass.input.forceActiveFocus()
    }
    Field {
        id: pass
        label: "Password"
        password: true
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
        hint: "The address the server admin gave you."
        hints: Qt.ImhUrlCharactersOnly | Qt.ImhNoAutoUppercase
    }
    Txt {
        width: parent.width; kind: "caption"; muted: true
        text: AccountVM.busy ? "Making your key from the password — a few seconds…"
                             : "Your password never leaves this phone. Only a key made from it does."
    }

    footer: [
        PrimaryButton {
            text: AccountVM.busy || root.waitingForSync ? "SIGNING IN…" : root.waitLeft > 0 ? "WAIT A MINUTE" : "SIGN IN"
            enabled: root.complete && !AccountVM.busy && !root.waitingForSync && root.waitLeft === 0
            onClicked: root.submit()
        },
        Btn { fill: true; kind: "text"; text: "Forgot password?"; onClicked: Nav.sheet("ForgotSheet") },
        Btn {
            fill: true; kind: "text"; text: "Join with an invite instead"
            onClicked: Nav.replace("Join", {fromFirstRun: root.fromFirstRun, onDone: root.onDone})
        }
    ]
}
