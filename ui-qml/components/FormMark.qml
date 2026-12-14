import QtQuick

// The numbered dot of a form point: on the how-to picture and in the list under it.
Rectangle {
    property int n: 0                        // 0 = a plain dot
    width: 22; height: 22; radius: 11
    color: Theme.muscleMain
    border.width: 2; border.color: "#FFFFFF"
    Text {
        anchors.centerIn: parent
        visible: parent.n > 0
        text: parent.n
        color: "#FFFFFF"; font.pixelSize: 12; font.bold: true
    }
}
