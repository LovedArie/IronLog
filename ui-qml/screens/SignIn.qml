import QtQuick

// AC-1 Sign in — get into an existing account on this device.
// The password never leaves the phone: a key made from it does (arc42 §8.8).
//
//   Nav.open("SignIn")                      from Settings → Account
//   Nav.open("SignIn", { firstRun: true })  from the first-run welcome
AppScreen {
    id: root
    property bool firstRun: false
    property string error: ""
    property int waitLeft: 0                  // seconds of the server's login brake
    property bool waitingForLog: false        // signed in from first run; the first sync is running
    property bool editServer: false
    readonly property bool ready: user.text.trim().length >= 3 && pass.text.length > 0 && server.text.trim() !== ""
    title: "Sign in"

    function submit() {
        if (!ready || SyncVM.busy || waitLeft > 0) return
        error = ""
        SyncVM.signIn(server.text, user.text, pass.text)
    }
    function done() {
        if (!firstRun) { Nav.replace("Account"); Nav.snack("Signed in. Your log and settings synced."); return }
        if (App.onboarded) { Nav.home(0); Nav.snack("Signed in. Your log and settings synced.") }
        else { Nav.back(); Nav.snack("Signed in. This account has no set-up yet: answer the questions once.") }
    }

    Connections {
        target: SyncVM
        function onAuthDone(code, waitSeconds, joined) {
            if (joined) return
            if (code === "") { root.waitingForLog = true; return }
            root.error = SyncVM.errorText(code)
            root.flickable.contentY = 0      // the message is at the top
            if (code === "wrong_login") pass.text = ""
            if (code === "wait") root.waitLeft = waitSeconds
        }
        function onSynced() { if (root.waitingForLog) { root.waitingForLog = false; root.done() } }
        function onChanged() {
            // The first sync could not finish (connection lost right after signing in): don't hang here.
            if (root.waitingForLog && (SyncVM.state === "offline" || SyncVM.state === "error")) { root.waitingForLog = false; root.done() }
        }
    }
    Timer { interval: 1000; repeat: true; running: root.waitLeft > 0; onTriggered: root.waitLeft -= 1 }

    Card {
        visible: root.error !== ""
        accent: "alert"
        Accessible.role: Accessible.AlertMessage
        Txt { width: parent.width; color: Theme.danger; font.weight: Font.DemiBold; text: "▲ " + root.error }
    }

    Field { id: user; label: "Username"; input.inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText; onAccepted: pass.input.forceActiveFocus() }
    Field { id: pass; label: "Password"; password: true; onAccepted: root.submit() }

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
            hint: "The address of your IronLog server. Most people set it once."
            input.inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
        }
    }

    Txt {
        width: parent.width; kind: "label"; muted: true
        text: "Your password never leaves this device. Only a key made from it does."
    }
    Txt {
        width: parent.width; kind: "label"; muted: true
        text: "Forgot your password? Ask the server admin to set a new one. Your log stays on the server and on your devices."
    }

    footer: [
        PrimaryButton {
            enabled: root.ready && !SyncVM.busy && !root.waitingForLog && root.waitLeft === 0
            text: root.waitLeft > 0 ? "WAIT A MINUTE (" + root.waitLeft + ")"
                : SyncVM.busy || root.waitingForLog ? "SIGNING IN…" : "SIGN IN"
            onClicked: root.submit()
        },
        Btn { fill: true; kind: "text"; text: "Join with an invite instead"; onClicked: Nav.replace("Join", { firstRun: root.firstRun }) }
    ]
}
