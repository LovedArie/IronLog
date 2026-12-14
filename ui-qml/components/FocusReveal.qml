import QtQuick

// Scrolls a pane so the control that just got the keyboard focus is in view.
//   Flickable { id: flick … }   FocusReveal { pane: flick }
Connections {
    required property Flickable pane
    target: Nav.shell
    function onActiveFocusItemChanged() {
        const it = Nav.shell.activeFocusItem
        if (!it || !Nav.keyboardNav) return
        for (let p = it.parent; p; p = p.parent) {
            if (p !== pane.contentItem) continue
            const y = it.mapToItem(pane.contentItem, 0, 0).y
            const last = Math.max(0, pane.contentHeight - pane.height)
            if (y < pane.contentY + Theme.s) pane.contentY = Math.max(0, y - Theme.l)
            else if (y + it.height > pane.contentY + pane.height - Theme.s)
                pane.contentY = Math.min(last, y + it.height + Theme.l - pane.height)
            return
        }
    }
}