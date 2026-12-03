import QtQuick
import IronLog
// ON-2 "Keep your log in sync?" (a fresh log opens first run by itself).
QtObject { Component.onCompleted: Nav.replace("Onboarding", {step: 2}) }
