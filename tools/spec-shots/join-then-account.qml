import QtQuick
import IronLog
// Device 1: join the test server, then show Account & sync.
// The server is the one shoot-account.sh starts on 127.0.0.1:18081.
Item {
    Connections {
        target: AccountVM
        function onAccountDone(code, retryAfter, message) {
            if (code !== "") console.warn("spec-shots: join failed:", code, message)
            Nav.home(0)
            Nav.open("Account")
        }
    }
    Component.onCompleted: AccountVM.join("http://127.0.0.1:18081", "test-invite", "arie", "purple lunges before breakfast")
}
