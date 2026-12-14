import QtQuick

// A choice chip. `checked` fills it; `suggested` marks the app's guess
// ("same as last time") with a thick outline — never colour alone.
Rectangle {
    id: root
    property string text: ""
    property bool checked: false
    property bool suggested: false
    property bool compact: false           // number chips (0–10)
    signal clicked()
    implicitWidth: Math.max(compact ? 44 : Theme.tap, label.implicitWidth + 2 * (compact ? Theme.s : Theme.l))
    implicitHeight: Theme.tap
    width: implicitWidth; height: implicitHeight
    radius: height / 2
    color: checked ? Theme.primary : Theme.surface
    border.width: suggested && !checked ? 2 : 1
    border.color: checked || suggested ? Theme.primary : Theme.outline
    opacity: enabled ? 1 : 0.4
    Accessible.role: Accessible.CheckBox
    Accessible.name: text
    Accessible.checked: checked
    Text {
        id: label
        anchors.centerIn: parent
        text: (root.checked && !root.compact ? "✓ " : "") + root.text
        color: root.checked ? Theme.inkOnPrimary : Theme.ink
        font.pixelSize: 14; font.weight: Font.Medium
    }
    activeFocusOnTab: true
    Keys.onReturnPressed: root.clicked()
    Keys.onEnterPressed: root.clicked()
    Keys.onSpacePressed: root.clicked()
    // ← → move along the chips of one group.
    function _step(forward) {
        const n = nextItemInFocusChain(forward)
        if (n && n !== root && n.parent === root.parent) n.forceActiveFocus(forward ? Qt.TabFocusReason : Qt.BacktabFocusReason)
    }
    Keys.onLeftPressed: _step(false)
    Keys.onRightPressed: _step(true)
    FocusRing {}
    Hit { onClicked: root.clicked() }
}
