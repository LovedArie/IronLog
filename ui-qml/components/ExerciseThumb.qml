import QtQuick

// 84 × 62 how-to picture; tap → how-to sheet (TN-9).
Rectangle {
    id: root
    property string exerciseId: ""
    property string letter: ""               // shown when there is no picture (e.g. "R" for a RAMP step)
    readonly property url _src: { App.watch(App.rev); return App.howUrl(exerciseId) }
    width: 84; height: 62; radius: 10
    color: String(_src) !== "" ? "#FFFFFF" : Theme.surfaceVariant
    border.width: 1; border.color: Theme.surfaceVariant
    clip: true
    Accessible.role: Accessible.Button
    Accessible.name: "How to do it"
    Image {
        anchors.fill: parent; anchors.margins: 1
        visible: String(root._src) !== ""
        source: root._src
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        sourceSize.width: 252
    }
    Text {
        visible: String(root._src) === ""
        anchors.centerIn: parent
        text: root.letter !== "" ? root.letter : "?"
        color: Theme.inkMuted; font.pixelSize: 22; font.bold: true
    }
    property var pickAction: null            // function; default = open the how-to sheet
    function open() { if (pickAction) pickAction(); else Nav.sheet("HowToSheet", {exerciseId: root.exerciseId}) }
    activeFocusOnTab: true
    Keys.onReturnPressed: open()
    Keys.onEnterPressed: open()
    Keys.onSpacePressed: open()
    FocusRing {}
    Hit { onClicked: root.open() }
}
