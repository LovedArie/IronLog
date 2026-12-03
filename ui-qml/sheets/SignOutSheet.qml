import QtQuick

// AC-3 "Sign out?" — this phone, or another device of the same account.
//   Nav.sheet("SignOutSheet", {})                                  this phone
//   Nav.sheet("SignOutSheet", {deviceId: "3f9a…", label: "Windows PC"})   another device
// Either way the log stays where it is: signing out only stops syncing.
Sheet {
    id: root
    property string deviceId: ""
    property string label: ""
    readonly property bool thisPhone: deviceId === ""
    title: thisPhone ? "Sign out of this phone?" : "Sign out " + label + "?"

    Txt {
        width: parent.width
        text: root.thisPhone
              ? "Your log stays on this phone. It stops syncing until you sign in again."
              : "It stops syncing until someone signs in there again. Its own copy of the log stays on it."
    }

    footer: [
        Btn {
            fill: true; kind: "danger"
            text: "SIGN OUT"
            onClicked: {
                if (root.thisPhone) {
                    AccountVM.signOut()
                    Nav.snack("Signed out. Your log stays on this phone.")
                } else {
                    AccountVM.revokeDevice(root.deviceId)
                    Nav.snack(root.label + " is signed out")
                }
                root.close()
            }
        },
        Btn { fill: true; text: "Cancel"; onClicked: root.close() }
    ]
}
