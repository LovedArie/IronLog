import QtQuick
import IronLog
// AC-1 Sign in, after a wrong password.
QtObject {
    Component.onCompleted: {
        Nav.home(0)
        const screen = Nav.open("SignIn")
        screen.error = AccountVM.errorText("wrong", 0)
    }
}
