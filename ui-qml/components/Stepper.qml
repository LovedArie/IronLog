import QtQuick
import QtQuick.Controls.Basic

// [−] value [+] with 56 dp buttons; tap the value to type it (G2).
//   Stepper { value: 20; step: 5; from: 0; to: 500; display: "20 lb"; onMoved: v => … }
Item {
    id: root
    property real value: 0
    property real step: 1
    property real from: 0
    property real to: 9999
    property string display: String(value)     // what to show (with the unit)
    property string label: ""                  // small caption under the value
    property bool editable: true
    signal moved(real value)
    width: parent ? parent.width : 0
    implicitHeight: Theme.tapPrimary
    function _set(v) { const c = Math.max(from, Math.min(to, v)); if (c !== value) root.moved(c) }
    function _edit(first) {
        if (!editable) return
        field.text = first !== undefined ? first : String(root.value)
        field.visible = true; field.forceActiveFocus()
        if (first === undefined) field.selectAll()
    }
    // One stop for the keyboard: ↑ ↓ (or + −) step, a digit starts typing the value.
    activeFocusOnTab: true
    Keys.onUpPressed: _set(value + step)
    Keys.onDownPressed: _set(value - step)
    readonly property bool enterPassesOn: true   // Enter is the screen's primary button, not this control's
    Keys.onPressed: event => {
        if (event.text === "+") _set(value + step)
        else if (event.text === "-") _set(value - step)
        else if (editable && /^[0-9.,]$/.test(event.text)) _edit(event.text)
        else return
        event.accepted = true
    }
    FocusRing { anchors.margins: -5; radius: Theme.tapPrimary / 2 + 5 }
    Btn {
        id: minus
        anchors.left: parent.left
        width: Theme.tapPrimary; minHeight: Theme.tapPrimary
        text: "−"; fontSize: 24; enabled: root.value > root.from
        onClicked: root._set(root.value - root.step)
        activeFocusOnTab: false
        Accessible.name: "Less"
    }
    Btn {
        id: plus
        anchors.right: parent.right
        width: Theme.tapPrimary; minHeight: Theme.tapPrimary
        text: "+"; fontSize: 24; enabled: root.value < root.to
        onClicked: root._set(root.value + root.step)
        activeFocusOnTab: false
        Accessible.name: "More"
    }
    Column {
        anchors { left: minus.right; right: plus.left; verticalCenter: parent.verticalCenter }
        visible: !field.visible
        Txt { width: parent.width; kind: "number"; horizontalAlignment: Text.AlignHCenter; text: root.display }
        Txt { width: parent.width; kind: "caption"; muted: true; horizontalAlignment: Text.AlignHCenter; text: root.label; visible: text !== "" }
    }
    MouseArea {
        anchors { left: minus.right; right: plus.left; top: parent.top; bottom: parent.bottom }
        enabled: root.editable && !field.visible
        cursorShape: Qt.IBeamCursor
        onClicked: root._edit()
    }
    TextField {
        id: field
        visible: false
        anchors { left: minus.right; right: plus.left; verticalCenter: parent.verticalCenter; margins: Theme.s }
        horizontalAlignment: Text.AlignHCenter
        inputMethodHints: Qt.ImhFormattedNumbersOnly
        font.pixelSize: 22; font.bold: true
        color: Theme.ink
        background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.primary; border.width: 2 }
        function commit() { const v = parseFloat(text.replace(",", ".")); if (!isNaN(v)) root._set(v); visible = false }
        onAccepted: { const typed = activeFocus; commit(); if (typed) root.forceActiveFocus(Qt.TabFocusReason) }
        Keys.onEscapePressed: { visible = false; root.forceActiveFocus(Qt.TabFocusReason) }
        onActiveFocusChanged: if (!activeFocus && visible) commit()
    }
}
