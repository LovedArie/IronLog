pragma Singleton
import QtQuick

// Navigation from anywhere. Screens and sheets are QML files found by name:
//   Nav.open("Stretch", {routine: "morning"})   full-screen flow (ui-qml/screens/Stretch.qml)
//   Nav.sheet("WhySheet", {title: "…"})          bottom sheet    (ui-qml/sheets/WhySheet.qml)
//   Nav.snack("Set deleted", "Undo", () => App.undo())
QtObject {
    property var shell: null                 // set by Main.qml
    readonly property int depth: shell ? shell.depth : 0
    readonly property bool compact: shell ? shell.compact : true   // the phone layout (UI spec DW-1)
    property bool hasMouse: false            // a mouse or trackpad has moved over the window (DW-6)
    property bool keyboardNav: false         // the focus was last moved by Tab, not by a click: show the ring

    function open(name, props) { return shell.openScreen(name, props || {}, false) }
    function replace(name, props) { return shell.openScreen(name, props || {}, true) }
    function back() { shell.back() }
    function home(tab) { shell.home(tab === undefined ? -1 : tab) }   // close every flow; optionally switch tab
    function tab(index) { shell.tab = index }                         // 0 Today · 1 Log · 2 Progress · 3 You
    function sheet(name, props) { return shell.openSheet(name, props || {}) }
    function closeSheet(sheet) { shell.closeSheet(sheet || null) }
    function snack(text, action, callback) { shell.showSnack(text, action || "", callback || null) }
}
