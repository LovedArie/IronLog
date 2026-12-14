import QtQuick

// The how-to picture of an exercise (ADR-025), or of a stretch with `stretchKey`.
// With `view` ("form", "avoid") it is a further picture of the exercise.
// `marks` puts the numbered dots of the form check on the picture.
// A missing picture falls back to a plain box with the name.
Rectangle {
    id: root
    property string exerciseId: ""
    property string stretchKey: ""
    property string fallbackText: ""
    property string view: ""
    property var marks: []                   // App.exercise(id).form; points with x < 0 get no dot
    readonly property url _src: {
        App.watch(App.rev)
        if (view !== "") return App.extraUrl(exerciseId, view)
        return stretchKey !== "" ? App.stretchUrl(stretchKey) : App.howUrl(exerciseId)
    }
    readonly property bool hasPicture: String(_src) !== ""
    readonly property bool _woman: String(_src).indexOf("-woman.") >= 0   // which picture is really shown
    width: parent ? parent.width : 0
    implicitHeight: width * 2 / 3
    height: implicitHeight
    radius: 10
    color: hasPicture ? "#FFFFFF" : Theme.surfaceVariant
    clip: true
    Image {
        id: img
        anchors.fill: parent
        visible: root.hasPicture
        source: root._src
        fillMode: Image.PreserveAspectFit
        asynchronous: true
        sourceSize.width: 900
    }
    Item {
        id: painted                          // the part of the box the picture covers
        anchors.centerIn: parent
        width: img.paintedWidth; height: img.paintedHeight
        visible: root.hasPicture && img.status === Image.Ready
        Repeater {
            model: root.marks
            FormMark {
                required property var modelData
                required property int index
                readonly property real px: root._woman ? modelData.xWoman : modelData.x
                readonly property real py: root._woman ? modelData.yWoman : modelData.y
                visible: px >= 0
                n: index + 1
                x: px * painted.width - width / 2
                y: py * painted.height - height / 2
            }
        }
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
