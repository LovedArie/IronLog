import QtQuick
import IronLog
// AC-3 Account & sync, as it is (signed out or signed in).
QtObject { Component.onCompleted: { Nav.home(0); Nav.open("Account") } }
