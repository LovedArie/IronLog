import QtQuick
import QtQuick.Controls.Basic

// A labelled text field with a hint line. `bad` turns the hint into an error
// (the hint text must carry a ▲ too: never colour alone).
Column {
    id: root
    property string label: ""
    property alias text: input.text
    property string placeholder: ""
    property string hint: ""
    property bool bad: false
    property bool password: false
    property bool numeric: false
    property bool multiline: false
    property int hints: 0                     // extra keyboard hints, e.g. Qt.ImhNoAutoUppercase
    property bool code: false                 // monospace capitals (invite codes)
    property alias input: input
    signal edited(string text)
    signal accepted()
    width: parent ? parent.width : 0
    spacing: Theme.xs
    property bool _show: false
    Txt { width: parent.width; kind: "label"; text: root.label; visible: text !== ""; font.weight: Font.DemiBold }
    Row {
        width: parent.width; spacing: Theme.s
        TextField {
            id: input
            width: parent.width - (showBtn.visible ? showBtn.width + Theme.s : 0)
            height: Math.max(Theme.tap, implicitHeight)
            placeholderText: root.placeholder
            placeholderTextColor: Theme.outline
            echoMode: root.password && !root._show ? TextInput.Password : TextInput.Normal
            inputMethodHints: root.hints | (root.numeric ? Qt.ImhFormattedNumbersOnly
                                            : root.password ? Qt.ImhSensitiveData | Qt.ImhNoPredictiveText : Qt.ImhNone)
            wrapMode: root.multiline ? TextInput.Wrap : TextInput.NoWrap
            color: Theme.ink
            font.pixelSize: 16
            font.family: root.code ? "monospace" : Qt.application.font.family
            font.capitalization: root.code ? Font.AllUppercase : Font.MixedCase
            leftPadding: Theme.m; rightPadding: Theme.m
            background: Rectangle {
                radius: Theme.radius; color: Theme.surface
                border.width: input.activeFocus ? 2 : 1
                border.color: root.bad ? Theme.danger : input.activeFocus ? Theme.primary : Theme.outline
            }
            onTextEdited: root.edited(text)
            onAccepted: root.accepted()
        }
        Btn { id: showBtn; visible: root.password; kind: "text"; text: root._show ? "Hide" : "Show"; onClicked: root._show = !root._show }
    }
    Txt {
        width: parent.width; kind: "caption"
        text: root.hint; visible: text !== ""
        color: root.bad ? Theme.danger : Theme.inkMuted
        font.weight: root.bad ? Font.DemiBold : Font.Normal
    }
}
