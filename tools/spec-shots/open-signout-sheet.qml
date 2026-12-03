import QtQuick
import IronLog
// AC-3 "Sign out of this phone?"
QtObject { Component.onCompleted: { Nav.home(0); Nav.open("Account"); Nav.sheet("SignOutSheet", {}) } }
