import QtQuick

// Shown above the tabs while a session runs in the background (TD-4).
// Height 0 when no session is running.
Item {
    width: parent ? parent.width : 0
    height: 0
}
