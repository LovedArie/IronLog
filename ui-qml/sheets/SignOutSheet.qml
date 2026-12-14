import QtQuick

// Confirm signing out (AC-3): this phone, or another device of the account.
//
//   Nav.sheet("SignOutSheet")                                         this phone
//   Nav.sheet("SignOutSheet", { deviceId: "…", deviceName: "Windows PC" })
Sheet {
    id: root
    property string deviceId: ""
    property string deviceName: ""
    readonly property bool other: deviceId !== ""
    title: other ? "Sign out " + deviceName + "?" : "Sign out of this device?"

    Txt {
        width: parent.width
        text: root.other
            ? "It stops syncing until someone signs in there again. Its own copy of the log stays on it."
            : "Your log stays on this device. It stops syncing until you sign in again."
    }
    footer: [
        Btn {
            fill: true; kind: "danger"; text: "SIGN OUT"
            onClicked: {
                if (root.other) SyncVM.revokeDevice(root.deviceId)
                else SyncVM.signOut()
                root.close()
                Nav.snack(root.other ? root.deviceName + " signed out" : "Signed out. Your log stays on this device.")
            }
        },
        Btn { fill: true; kind: "text"; text: "Cancel"; onClicked: root.close() }
    ]
}
