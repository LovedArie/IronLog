import QtQuick
import QtQuick.Controls.Basic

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
    // A page (Settings, Backups…) rather than a task flow: from 600 dp wide the
    // rail stays, and the page lays itself out in what is left (UI spec DW-4).
    property bool page: false
    // Two panes when both fit (UI spec DW-4): what a SidePane { } holds
    // moves to a pane on the left, the rest and the footer stay on the right.
    property bool panes: false
    readonly property bool twoPane: panes && !Nav.compact && _areaW >= Theme.panesMin
    property alias sideColumn: sideCol
    // Bare: the screen lays out the area under the top bar itself (`overlay`),
    // up to `bareMax` wide; the column and the footer are not shown. The
    // content can move there with Portal { }.
    property bool bare: false
    property int bareMax: 1560
    property alias overlay: overlayItem.data
    readonly property int _bareW: Math.max(0, Math.min(width - _inset - 2 * _side, bareMax))
    readonly property int _bareX: _inset + Math.round((width - _inset - _bareW) / 2)
    property var primaryOverride: null        // the primary button, when it is not a direct child of the footer
    color: Theme.background

    // One column, centred, with a maximum width; the header and the footer are
    // as wide as the column they belong to (UI spec 11, DW-1 and DW-2).
    readonly property int _inset: page && !Nav.compact ? Theme.railW : 0
    readonly property int _side: Nav.compact ? Theme.l : Theme.xl
    readonly property int _areaW: Math.max(0, Math.min(width - _inset - 2 * _side, Theme.contentMax))
    readonly property int _sideW: Math.min(Theme.paneSideMax, Math.max(Theme.paneSideMin, Math.round((_areaW - Theme.paneGap) * 0.4)))
    readonly property int _mainW: Math.max(0, Math.min(Theme.paneMainMax, _areaW - Theme.paneGap - _sideW))
    readonly property int _panesW: _sideW + Theme.paneGap + _mainW
    readonly property int _panesX: _inset + Math.round((width - _inset - _panesW) / 2)
    readonly property int _colW: twoPane ? _mainW : Math.max(0, Math.min(width - _inset - 2 * _side, Theme.colMax))
    readonly property int _colX: twoPane ? _panesX + _sideW + Theme.paneGap : _inset + Math.round((width - _inset - _colW) / 2)
    readonly property int _footW: Nav.compact ? _colW : Math.min(_colW, Theme.btnMax)
    readonly property int footerHeight: bottomArea.height   // the shell lifts the snackbar above it
    function goBack() { if (backAction) backAction(); else Nav.back() }
    // Enter presses the primary button (a session: LOG SET). Off by default: on
    // most screens a stray Enter must not save or start anything.
    property bool enterPrimary: false
    function primaryButton() {
        if (primaryOverride) return primaryOverride.visible && primaryOverride.enabled ? primaryOverride : null
        for (let i = 0; i < foot.children.length; ++i) {
            const b = foot.children[i]
            if (b.visible && b.enabled && b.kind === "primary" && typeof b.clicked === "function") return b
        }
        return null
    }

    MouseArea { anchors.fill: parent }        // swallow taps that miss a control
    HoverHandler { id: paneHover }
    FocusReveal { pane: flick }
    FocusReveal { pane: sideFlick }
    Item {
        id: top
        // Spans both panes.
        x: (root.bare ? root._bareX : root.twoPane ? root._panesX : root._colX) - Theme.l
        width: (root.bare ? root._bareW : root.twoPane ? root._panesW : root._colW) + 2 * Theme.l; height: 64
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
        visible: !root.bare
        anchors { top: top.bottom; left: parent.left; right: parent.right; bottom: bottomArea.top }
        contentHeight: col.implicitHeight + Theme.xl
        interactive: root.scrollable && contentHeight > height
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        // At the right edge of the column it scrolls, not of the window.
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
        visible: root.twoPane && !root.bare
        x: root._panesX; width: root._sideW
        anchors { top: top.bottom; bottom: parent.bottom }
        contentHeight: sideCol.implicitHeight + Theme.xl
        interactive: contentHeight > height
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: PaneScroll {
            parent: sideFlick.parent
            x: sideFlick.x + sideFlick.width + 6; y: sideFlick.y; height: sideFlick.height
            paneHovered: paneHover.hovered
        }
        PaneColumn { id: sideCol; width: parent.width }
    }
    Item {
        id: overlayItem
        visible: root.bare
        x: root._bareX; width: root._bareW
        anchors { top: top.bottom; bottom: parent.bottom }
    }
    Rectangle {
        id: bottomArea
        anchors { left: parent.left; leftMargin: root.twoPane ? root._colX - Theme.paneGap / 2 : 0; right: parent.right; bottom: parent.bottom }
        height: !root.bare && foot.children.length > 0 ? foot.implicitHeight + 2 * Theme.m : 0
        visible: height > 0
        color: Theme.background
        Rectangle { width: parent.width; height: 1; color: Theme.surfaceVariant }
        Column {
            id: foot
            x: root.twoPane ? Theme.paneGap / 2 + Math.round((root._colW - width) / 2)
                            : root._inset + Math.round((parent.width - root._inset - width) / 2)
            y: Theme.m
            width: root._footW
            spacing: Theme.s
        }
    }
}
