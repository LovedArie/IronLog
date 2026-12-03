import QtQuick
import IronLog
// Device 2: sign in to the same account, then show Account & sync (two devices).
Item {
    Connections {
        target: AccountVM
        function onAccountDone(code, retryAfter, message) {
            if (code !== "") console.warn("spec-shots: sign in failed:", code, message)
            Nav.home(0)
            Nav.open("Account")
        }
    }
    Component.onCompleted: AccountVM.signIn("http://127.0.0.1:18081", "arie", "purple lunges before breakfast")
}
