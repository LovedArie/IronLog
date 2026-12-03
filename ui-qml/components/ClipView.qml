import QtQuick

// The short clip of an exercise. Without the Qt Multimedia module (or with
// Reduce motion on, until Play is tapped) it shows the how-to picture.
Item {
    id: root
    property string exerciseId: ""
    property bool playing: !Theme.reduceMotion
    readonly property url _clip: { App.watch(App.rev); return App.clipUrl(exerciseId) }
    readonly property bool canPlay: App.hasMultimedia && String(_clip) !== ""
    width: parent ? parent.width : 0
    implicitHeight: still.implicitHeight
    height: implicitHeight
    HowImage { id: still; exerciseId: root.exerciseId; visible: !(root.canPlay && root.playing) }
    Loader {
        anchors.fill: parent
        active: root.canPlay && root.playing
        source: active ? "ClipVideo.qml" : ""
        onLoaded: item.source = root._clip
    }
    Btn {
        visible: root.canPlay && !root.playing
        anchors.centerIn: parent
        kind: "tonal"; text: "▶ Play"
        onClicked: root.playing = true
    }
}
