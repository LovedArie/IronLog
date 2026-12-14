import QtQuick

// An on/off switch. Toggle { checked: Prefs.sounds; onToggled: v => Prefs.sounds = v }
Rectangle {
    id: root
    property bool checked: false
    signal toggled(bool value)
    implicitWidth: 52; implicitHeight: 32
    width: implicitWidth; height: implicitHeight
    radius: 16
    color: checked ? Theme.primary : Theme.surfaceVariant
    border.width: 1
    border.color: checked ? Theme.primary : Theme.outline
    Accessible.role: Accessible.CheckBox
    Accessible.checked: checked
    Rectangle {
        width: 24; height: 24; radius: 12; y: 4
        x: root.checked ? 24 : 4
        color: root.checked ? Theme.inkOnPrimary : Theme.outline
        Behavior on x { NumberAnimation { duration: Theme.durValue } }
    }
    activeFocusOnTab: true
    Keys.onReturnPressed: root.toggled(!root.checked)
    Keys.onEnterPressed: root.toggled(!root.checked)
    Keys.onSpacePressed: root.toggled(!root.checked)
    FocusRing {}
    Hit { anchors.margins: -8; radius: 24; onClicked: root.toggled(!root.checked) }
}
