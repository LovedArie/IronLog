import QtQuick

// A full-screen flow page (opened with Nav.open). Top bar with ‹ Back (or ✕),
// scrolling content, and a bottom area for the one primary button.
//
//   AppScreen {
//       title: "Body limitations"
//       Card { … }                              // content, top to bottom
//       footer: PrimaryButton { text: "Save" }   // bottom, always visible
//   }
Rectangle {
    id: root
    property string title: ""
    property string subtitle: ""
    property bool closeIcon: false            // ✕ instead of ‹ (flows you stop, not leave)
    property bool showBack: true
    property var backAction: null             // function; default = Nav.back()
    default property alias content: col.data
    property alias footer: foot.data
    property alias actions: actionRow.data    // buttons at the top right
    property alias spacing: col.spacing
    property alias flickable: flick
    property bool scrollable: true
    color: Theme.background
    function goBack() { if (backAction) backAction(); else Nav.back() }

    MouseArea { anchors.fill: parent }        // swallow taps that miss a control
    Item {
        id: top
        width: parent.width; height: 64
        Btn {
            id: backBtn
            visible: root.showBack
            anchors { left: parent.left; leftMargin: Theme.s; verticalCenter: parent.verticalCenter }
            kind: "text"; width: Theme.tap; fontSize: 26
            text: root.closeIcon ? "×" : "‹"
            Accessible.name: root.closeIcon ? "Close" : "Back"
            onClicked: root.goBack()
        }
        Column {
            anchors { left: backBtn.visible ? backBtn.right : parent.left; leftMargin: backBtn.visible ? Theme.xs : Theme.l
                      right: actionRow.left; rightMargin: Theme.s; verticalCenter: parent.verticalCenter }
            Txt { width: parent.width; kind: "headline"; text: root.title; elide: Text.ElideRight; wrapMode: Text.NoWrap }
            Txt { width: parent.width; kind: "label"; muted: true; text: root.subtitle; visible: text !== ""; elide: Text.ElideRight; wrapMode: Text.NoWrap }
        }
        Row {
            id: actionRow
            anchors { right: parent.right; rightMargin: Theme.l; verticalCenter: parent.verticalCenter }
            spacing: Theme.s
        }
    }
    Flickable {
        id: flick
        anchors { top: top.bottom; left: parent.left; right: parent.right; bottom: bottomArea.top }
        contentHeight: col.implicitHeight + Theme.xl
        interactive: root.scrollable && contentHeight > height
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        Column {
            id: col
            x: Theme.l
            width: Math.min(flick.width - 2 * Theme.l, 720)
            spacing: Theme.m
        }
    }
    Rectangle {
        id: bottomArea
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: foot.children.length > 0 ? foot.implicitHeight + 2 * Theme.m : 0
        visible: height > 0
        color: Theme.background
        Rectangle { width: parent.width; height: 1; color: Theme.surfaceVariant }
        Column {
            id: foot
            x: Theme.l; y: Theme.m
            width: Math.min(parent.width - 2 * Theme.l, 720)
            spacing: Theme.s
        }
    }
}
