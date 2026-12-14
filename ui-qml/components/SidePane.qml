import QtQuick

// Content that sits in the column on a phone, and in the side pane of its
// screen (an AppScreen or a TabPage) when that shows two panes (UI spec 11,
// DW-3 and DW-4).
//
//   AppScreen {
//       id: root
//       panes: true
//       SidePane { screen: root; shown: hasPicture; Card { … the picture … } }
//       Card { … the timer … }
//   }
Item {
    id: slot
    required property var screen
    default property alias content: group.data
    // False when nothing inside should show. It can't be worked out here: a
    // hidden slot hides its content too, so the content would never count.
    property bool shown: true
    property bool move: true                  // false: stays in the column even with two panes
    // Place in the side pane when a screen has more than one SidePane: lower is
    // higher up. (Items land there in no fixed order, so it has to be said.)
    property int order: 0
    readonly property bool moved: move && screen.twoPane
    width: parent ? parent.width : 0
    height: moved ? 0 : group.implicitHeight
    visible: !moved && shown
    Column {
        id: group
        readonly property int paneOrder: slot.order
        parent: slot.moved ? slot.screen.sideColumn : slot
        function _tell() { if (parent && typeof parent.relayout === "function") Qt.callLater(parent.relayout) }
        onParentChanged: { if (parent === slot) y = 0; _tell() }
        onHeightChanged: _tell()
        onVisibleChanged: _tell()
        visible: slot.shown
        width: parent ? parent.width : 0
        spacing: Theme.m
    }
}