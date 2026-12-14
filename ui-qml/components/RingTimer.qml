import QtQuick
import QtQuick.Shapes

// A ring that fills as time passes, with a big number inside (holds, stretches).
//   RingTimer { progress: 0.4; text: "0:18"; caption: "Right side" }
Item {
    id: root
    property real progress: 0          // 0..1
    property string text: ""
    property string caption: ""
    property color ringColor: Theme.primary
    property string textKind: "timer"       // "display" for a small ring
    implicitWidth: 220; implicitHeight: 220
    width: implicitWidth; height: implicitHeight
    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: Theme.surfaceVariant; strokeWidth: 12; fillColor: "transparent"; capStyle: ShapePath.RoundCap
            PathAngleArc { centerX: root.width / 2; centerY: root.height / 2; radiusX: root.width / 2 - 10; radiusY: radiusX; startAngle: 0; sweepAngle: 360 }
        }
        ShapePath {
            strokeColor: root.ringColor; strokeWidth: 12; fillColor: "transparent"; capStyle: ShapePath.RoundCap
            PathAngleArc {
                centerX: root.width / 2; centerY: root.height / 2; radiusX: root.width / 2 - 10; radiusY: radiusX
                startAngle: -90; sweepAngle: 360 * Math.max(0.001, Math.min(1, root.progress))
            }
        }
    }
    Column {
        anchors.centerIn: parent
        Txt { anchors.horizontalCenter: parent.horizontalCenter; kind: root.textKind; text: root.text }
        Txt { anchors.horizontalCenter: parent.horizontalCenter; kind: "label"; muted: true; text: root.caption; visible: text !== "" }
    }
}
