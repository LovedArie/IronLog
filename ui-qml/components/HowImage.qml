import QtQuick

// The how-to picture of an exercise (ADR-025), or of a stretch with `stretchKey`.
// A missing picture falls back to a plain box with the name.
Rectangle {
    id: root
    property string exerciseId: ""
    property string stretchKey: ""
    property string fallbackText: ""
    readonly property url _src: { App.watch(App.rev); return stretchKey !== "" ? App.stretchUrl(stretchKey) : App.howUrl(exerciseId) }
    readonly property bool hasPicture: String(_src) !== ""
    width: parent ? parent.width : 0
    implicitHeight: width * 2 / 3
    height: implicitHeight
    radius: 10
    color: hasPicture ? "#FFFFFF" : Theme.surfaceVariant
    clip: true
    Image {
        anchors.fill: parent
        visible: root.hasPicture
        source: root._src
        fillMode: Image.PreserveAspectFit
        asynchronous: true
        sourceSize.width: 900
    }
    Txt {
        visible: !root.hasPicture
        anchors.centerIn: parent
        width: parent.width - 2 * Theme.l
        horizontalAlignment: Text.AlignHCenter
        muted: true; kind: "label"
        text: root.fallbackText !== "" ? root.fallbackText : "No picture yet"
    }
}
