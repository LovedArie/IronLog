import QtQuick

// The column of a side pane. Like Column, but it stacks its children by their
// `paneOrder`, not by the order they arrived in: SidePane groups are moved
// here one by one, in no fixed order.
Item {
    id: root
    property real spacing: Theme.m
    property real _h: 0
    implicitHeight: _h
    height: _h
    function relayout() {
        const kids = []
        for (let i = 0; i < children.length; ++i) if (children[i].visible && children[i].height > 0) kids.push(children[i])
        kids.sort((a, b) => (a.paneOrder || 0) - (b.paneOrder || 0))
        let y = 0
        for (let i = 0; i < kids.length; ++i) { kids[i].y = y; y += kids[i].height + spacing }
        _h = Math.max(0, y - spacing)
    }
    onChildrenChanged: Qt.callLater(relayout)
    onVisibleChanged: Qt.callLater(relayout)
}