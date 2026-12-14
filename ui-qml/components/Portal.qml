import QtQuick

// Content that sits here in the column, or in another place (`target`) when
// `active`: the same items, moved, so their state is kept. One Portal per
// target; the target is a plain Item of the wanted width:
//   Item { id: place; width: parent.width; height: childrenRect.height }
Item {
    id: slot
    property Item target: null
    property bool active: false
    // False when nothing inside should show (a hidden slot hides its content
    // too, so this can't be worked out here).
    property bool shown: true
    default property alias content: group.data
    property alias spacing: group.spacing
    readonly property bool moved: active && target !== null
    width: parent ? parent.width : 0
    height: moved || !shown ? 0 : group.implicitHeight
    visible: !moved && shown
    Column {
        id: group
        parent: slot.moved ? slot.target : slot
        onParentChanged: y = 0
        visible: slot.shown
        width: parent ? parent.width : 0
        spacing: Theme.m
    }
}