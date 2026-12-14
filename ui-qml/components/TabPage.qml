import QtQuick
import QtQuick.Controls.Basic

// One of the four tabs: a title, optional top-right actions, scrolling content.
Rectangle {
    id: root
    property string title: ""
    property string subtitle: ""
    default property alias content: col.data
    property alias actions: actionRow.data
    property alias footer: foot.data
    property alias spacing: col.spacing
    // Two panes when both fit (UI spec 11, DW-3): what a SidePane { } holds
    // moves to a pane on the right; the rest and the footer stay on the left.
    property bool panes: false
    readonly property bool twoPane: panes && !Nav.compact && _areaW >= Theme.panesMin
    property alias sideColumn: sideCol
    color: Theme.background

    // One column, centred, with a maximum width; the header and the footer are
    // as wide as the column they belong to (UI spec 11, DW-1 and DW-2).
    readonly property int _side: Nav.compact ? Theme.l : Theme.xl
    readonly property int _areaW: Math.max(0, Math.min(width - 2 * _side, Theme.contentMax))
    readonly property int _sideW: Math.min(Theme.paneSideMax, Math.max(Theme.paneSideMin, Math.round((_areaW - Theme.paneGap) * 0.4)))
    readonly property int _mainW: Math.max(0, Math.min(Theme.paneMainMax, _areaW - Theme.paneGap - _sideW))
    readonly property int _panesW: _mainW + Theme.paneGap + _sideW
    readonly property int _panesX: Math.round((width - _panesW) / 2)
    readonly property int _colW: twoPane ? _mainW : Math.max(0, Math.min(width - 2 * _side, Theme.colMax))
    readonly property int _colX: twoPane ? _panesX : Math.round((width - _colW) / 2)
    readonly property int _footW: Nav.compact ? _colW : Math.min(_colW, Theme.btnMax)
    readonly property int footerHeight: bottomArea.height   // the shell lifts the snackbar above it
    HoverHandler { id: paneHover }
    FocusReveal { pane: flick }
    FocusReveal { pane: sideFlick }
    Item {
        id: top
        // Spans both panes.
        x: root._colX - Theme.l; width: (root.twoPane ? root._panesW : root._colW) + 2 * Theme.l; height: 64
        Column {
            anchors { left: parent.left; leftMargin: Theme.l; right: actionRow.left; rightMargin: Theme.s; verticalCenter: parent.verticalCenter }
            Txt { width: parent.width; kind: "headline"; text: root.title }
            Txt { width: parent.width; kind: "label"; muted: true; text: root.subtitle; visible: text !== "" }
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
        interactive: contentHeight > height
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: PaneScroll {
            parent: flick.parent
            x: Math.min(root.width - width - 2, root._colX + root._colW + 6); y: flick.y; height: flick.height
            paneHovered: paneHover.hovered
        }
        Column {
            id: col
            x: root._colX
            width: root._colW
            spacing: Theme.m
        }
    }
    // The side pane: scrolls by itself, and runs down to the window's edge
    // beside the footer, which belongs to the main pane.
    Flickable {
        id: sideFlick
        visible: root.twoPane
        x: root._panesX + root._mainW + Theme.paneGap; width: root._sideW
        anchors { top: top.bottom; bottom: parent.bottom }
        contentHeight: sideCol.implicitHeight + Theme.xl
        interactive: contentHeight > height
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: PaneScroll {
            parent: sideFlick.parent
            x: Math.min(root.width - width - 2, sideFlick.x + sideFlick.width + 6); y: sideFlick.y; height: sideFlick.height
            paneHovered: paneHover.hovered
        }
        PaneColumn { id: sideCol; width: parent.width }
    }
    Rectangle {
        id: bottomArea
        anchors { left: parent.left; right: parent.right; rightMargin: root.twoPane ? root.width - (root._colX + root._colW + Theme.paneGap / 2) : 0; bottom: parent.bottom }
        height: foot.children.length > 0 ? foot.implicitHeight + 2 * Theme.m : 0
        visible: height > 0
        color: Theme.background
        Column {
            id: foot
            x: root.twoPane ? root._colX + Math.round((root._colW - width) / 2) : Math.round((parent.width - width) / 2)
            y: Theme.m; width: root._footW; spacing: Theme.s
        }
    }
}
