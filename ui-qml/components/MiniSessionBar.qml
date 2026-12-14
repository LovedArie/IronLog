import QtQuick

// The running session, one tap away (TD-4). Shows the guided session, or a
// running cardio session when the cardio slice is there. Zero height when
// nothing runs. It lives in the shell, so it also plays the "rest over" and
// "hold over" sounds while the session screen is closed.
Rectangle {
    id: root
    readonly property bool cardio: typeof CardioVM !== "undefined" && CardioVM.active
    readonly property bool strength: SessionVM.active
    readonly property bool active: strength || cardio
    readonly property int elapsed: {
        if (!strength) return 0
        if (SessionVM.rev < 0) return 0
        return Math.max(0, Math.floor((SessionVM.now - SessionVM.view().startMs) / 1000))
    }
    width: parent ? parent.width : 0
    height: active ? Theme.tapPrimary : 0
    visible: active
    color: Theme.primary
    Accessible.role: Accessible.Button
    Accessible.name: "Back to session: " + label.text
    Accessible.onPressAction: root.openIt()
    function openIt() { Nav.open(strength ? "Session" : "CardioSession") }

    Connections {
        target: SessionVM
        enabled: root.visible
        function onRestOver() { App.beep(); App.haptic(1) }
        function onHoldOver() { App.beep(); App.haptic(1) }
    }
    Text {
        id: icon
        anchors { left: parent.left; leftMargin: Theme.l; verticalCenter: parent.verticalCenter }
        text: "▶"; color: Theme.inkOnPrimary; font.pixelSize: 14
    }
    Text {
        id: label
        anchors { left: icon.right; leftMargin: Theme.s; right: time.left; rightMargin: Theme.s; verticalCenter: parent.verticalCenter }
        text: root.strength ? SessionVM.miniText : root.cardio ? CardioVM.miniText : ""
        color: Theme.inkOnPrimary
        font.pixelSize: 14; font.weight: Font.DemiBold
        elide: Text.ElideRight
    }
    Text {
        id: time
        anchors { right: parent.right; rightMargin: Theme.l; verticalCenter: parent.verticalCenter }
        visible: root.strength
        text: App.fmtTime(root.elapsed)
        color: Theme.inkOnPrimary
        font.pixelSize: 14; font.weight: Font.Bold
    }
    activeFocusOnTab: active
    Keys.onReturnPressed: root.openIt()
    Keys.onEnterPressed: root.openIt()
    Keys.onSpacePressed: root.openIt()
    FocusRing { anchors.margins: 2 }
    Hit { onClicked: root.openIt() }
}
