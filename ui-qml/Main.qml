import QtQuick
import QtQuick.Controls.Basic

// The app shell (UI spec §1): four tabs, full-screen flows on top, bottom
// sheets above those, a snackbar, and the mini session bar. Everything else
// reaches it through the Nav singleton.
ApplicationWindow {
    id: win
    width: 390; height: 844
    visible: true
    title: "IronLog"
    color: Theme.background

    property int tab: 0                               // 0 Today · 1 Log · 2 Progress · 3 You
    // Layout follows the window, not the device (UI spec 11, DW-1).
    readonly property bool compact: width < Theme.railAt || height < Theme.shortBelow
    // The rail shows over the four tabs and over pages; a task flow covers it (DW-4).
    readonly property bool railShown: !compact && (stack.depth === 0 || (stack.currentItem !== null && stack.currentItem.page === true))
    readonly property int depth: stack.depth
    readonly property var tabNames: ["Today", "Log", "Progress", "You"]
    property var sheets: []

    Component.onCompleted: {
        Nav.shell = win
        if (!App.onboarded && App.kv("onboarding.skipped") !== "1") openScreen("Onboarding", {}, false)
        if (App.notice !== "") showSnack(App.notice, "", null)
    }

    // ---- navigation (called through Nav) ----
    function openScreen(name, props, replace) {
        const url = Qt.resolvedUrl(name + ".qml")
        const item = replace && stack.depth > 0 ? stack.replace(url, props) : stack.push(url, props)
        if (!item) console.error("Nav: can't open screen", name)
        return item
    }
    function back() {
        if (sheets.length > 0) { closeSheet(null); return }
        // A screen may handle Back itself (confirm, step back in a wizard). Its
        // default goBack() calls Nav.back() again: that second call pops.
        if (!_inBack && stack.depth > 0 && stack.currentItem && typeof stack.currentItem.goBack === "function") {
            _inBack = true
            try { stack.currentItem.goBack() } finally { _inBack = false }
            return
        }
        popScreen()
    }
    property bool _inBack: false
    function popScreen() {
        if (stack.depth > 1) stack.pop()
        else if (stack.depth === 1) stack.clear(StackView.PopTransition)
        else if (tab !== 0) tab = 0
    }
    function home(toTab) {
        while (sheets.length > 0) closeSheet(null)
        stack.clear()
        if (toTab >= 0) tab = toTab
    }
    function openSheet(name, props) {
        const comp = Qt.createComponent(Qt.resolvedUrl(name + ".qml"))
        if (comp.status !== Component.Ready) { console.error("Nav: can't open sheet", name, comp.errorString()); return null }
        const opener = win.activeFocusItem
        const obj = comp.createObject(sheetLayer, props)
        if (obj) {
            _openers.push(opener)
            sheets.push(obj); sheetsChanged()
            obj.forceActiveFocus()            // the keyboard is now inside the sheet (DW-5)
        }
        return obj
    }
    function closeSheet(sheet) {
        const target = sheet || sheets[sheets.length - 1]
        const i = sheets.indexOf(target)
        if (i < 0) return
        sheets.splice(i, 1); sheetsChanged()
        const opener = _openers.splice(i, 1)[0]
        if (typeof target.closed === "function") target.closed()
        target.destroy()
        // The focus goes back to what opened the sheet, if it is still there.
        try { if (opener && opener.visible && opener.enabled) opener.forceActiveFocus(opener.focusReason) } catch (e) {}
    }
    property var _openers: []

    // ---- keyboard (UI spec 11, DW-6) ----
    // What the keyboard may reach: the sheet in front, else the screen in front
    // and the tab controls beside it. Nothing under a sheet or a screen.
    function frontLayers() {
        if (sheets.length > 0) return [sheets[sheets.length - 1]]
        const out = []
        if (stack.depth > 0) { if (stack.currentItem) out.push(stack.currentItem); if (railShown) out.push(rail) }
        else {
            const loader = tabLoaders.itemAt(tab)
            if (loader && loader.item) out.push(loader.item)
            out.push(compact ? bottomBar : rail)
        }
        if (snack.visible) out.push(snack)
        return out
    }
    function insideLayers(item, layers) {
        for (let p = item; p; p = p.parent) if (layers.indexOf(p) >= 0) return true
        return false
    }
    function focusNext(forward) {
        Nav.keyboardNav = true
        const layers = frontLayers()
        const from = activeFocusItem && insideLayers(activeFocusItem, layers) ? activeFocusItem : contentItem
        let it = from, first = null
        for (let i = 0; i < 2000; ++i) {
            it = it.nextItemInFocusChain(forward)
            if (!it || it === from || it === first) return
            if (first === null) first = it
            if (insideLayers(it, layers)) { it.forceActiveFocus(forward ? Qt.TabFocusReason : Qt.BacktabFocusReason); return }
        }
    }
    // Enter = the primary button of the sheet in front, or of a screen that asks
    // for it (a session). Not while a control that uses Enter itself has the focus.
    readonly property var enterTarget: {
        const f = activeFocusItem
        if (f && f.activeFocusOnTab === true && f.enterPassesOn !== true) return null
        const front = sheets.length > 0 ? sheets[sheets.length - 1]
                    : stack.depth > 0 && stack.currentItem && stack.currentItem.enterPrimary === true ? stack.currentItem : null
        return front && typeof front.primaryButton === "function" ? front.primaryButton() : null
    }
    function showSnack(text, action, callback) {
        snack.text = text; snack.action = action; snack.callback = callback
        snack.visible = true; snackTimer.restart()
    }

    // Off at the root (Today, nothing open): the shortcut would swallow Android's
    // back key there, and the app could never be left with it (docs/ANDROID.md).
    Shortcut { sequences: ["Esc", "Back"]; enabled: win.sheets.length > 0 || stack.depth > 0 || win.tab !== 0; onActivated: win.back() }
    Shortcut { sequence: "Tab"; onActivated: win.focusNext(true) }
    // One sequence only: Qt matches Shift+Tab against both spellings of the key,
    // and two matches in one Shortcut count as ambiguous and do nothing.
    Shortcut { sequence: "Shift+Tab"; onActivated: win.focusNext(false); onActivatedAmbiguously: win.focusNext(false) }
    Shortcut { sequences: ["Return", "Enter"]; enabled: win.enterTarget !== null; onActivated: win.enterTarget.clicked() }
    Repeater {
        model: 4
        Item {
            required property int index
            Shortcut {
                sequence: "Ctrl+" + (index + 1)
                enabled: win.sheets.length === 0 && (stack.depth === 0 || win.railShown)
                onActivated: win.home(index)
            }
        }
    }
    Shortcut { sequences: [StandardKey.Undo]; enabled: App.canUndo; onActivated: App.undo() }
    Shortcut { sequences: [StandardKey.Redo]; enabled: App.canRedo; onActivated: App.redo() }
    // Android's back button arrives as a close request: sheet → flow → Today → leave.
    // On a PC the close button closes the window, wherever you are.
    onClosing: close => {
        if (Qt.platform.os === "android" && (sheets.length > 0 || stack.depth > 0 || tab !== 0)) { close.accepted = false; win.back() }
    }

    // A mouse or a trackpad moved over the window: hover feedback and scrollbars come on.
    Item {
        anchors.fill: parent; z: 100
        HoverHandler {
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
            onHoveredChanged: if (hovered) Nav.hasMouse = true
        }
        // Any click or tap: the focus ring goes away until Tab is pressed again.
        PointHandler { onActiveChanged: if (active) Nav.keyboardNav = false }
    }

    // ---- tabs ----
    Item {
        id: pages
        anchors { fill: parent; leftMargin: win.compact ? 0 : rail.width; bottomMargin: win.compact ? bottomBar.height : 0 }
        Repeater {
            id: tabLoaders
            model: win.tabNames
            Loader {
                required property int index
                required property string modelData
                property bool seen: false
                anchors.fill: parent
                visible: win.tab === index
                onVisibleChanged: if (visible) seen = true
                Component.onCompleted: if (visible) seen = true
                active: seen
                source: modelData + "Tab.qml"
            }
        }
    }

    // Bottom bar on phones: mini session bar + tabs.
    Column {
        id: bottomBar
        visible: win.compact
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        MiniSessionBar { width: parent.width }
        Rectangle { width: parent.width; height: 1; color: Theme.surfaceVariant }
        Rectangle {
            width: parent.width; height: 64; color: Theme.surface
            Row {
                anchors.fill: parent
                Repeater {
                    model: win.tabNames
                    Item {
                        required property int index
                        required property string modelData
                        width: parent.width / 4; height: parent.height
                        Accessible.role: Accessible.PageTab
                        Accessible.name: modelData
                        activeFocusOnTab: true
                        Keys.onReturnPressed: win.tab = index
                        Keys.onEnterPressed: win.tab = index
                        Keys.onSpacePressed: win.tab = index
                        FocusRing { anchors.margins: 4; radius: Theme.radius }
                        Column {
                            anchors.centerIn: parent; spacing: 2
                            TabIcon { anchors.horizontalCenter: parent.horizontalCenter; name: modelData.toLowerCase(); color: win.tab === index ? Theme.primary : Theme.inkMuted }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData; font.pixelSize: 12; font.weight: Font.DemiBold; color: win.tab === index ? Theme.primary : Theme.inkMuted }
                        }
                        Hit { onClicked: win.tab = index }
                    }
                }
            }
        }
    }

    // Left rail from 600 dp wide. Above an open page, under a task flow.
    Rectangle {
        id: rail
        visible: !win.compact
        z: win.railShown ? 1 : 0
        width: Theme.railW
        anchors { left: parent.left; top: parent.top; bottom: parent.bottom }
        color: Theme.surface
        Column {
            anchors { top: parent.top; topMargin: Theme.xl; left: parent.left; right: parent.right }
            spacing: Theme.s
            Repeater {
                model: win.tabNames
                Item {
                    required property int index
                    required property string modelData
                    width: parent.width; height: 64
                    function pick() { if (stack.depth > 0) win.home(index); else win.tab = index }
                    Accessible.role: Accessible.PageTab
                    Accessible.name: modelData
                    activeFocusOnTab: true
                    Keys.onReturnPressed: pick()
                    Keys.onEnterPressed: pick()
                    Keys.onSpacePressed: pick()
                    FocusRing { anchors.margins: 6; radius: Theme.radius }
                    Column {
                        anchors.centerIn: parent; spacing: 2
                        TabIcon { anchors.horizontalCenter: parent.horizontalCenter; name: modelData.toLowerCase(); color: win.tab === index ? Theme.primary : Theme.inkMuted }
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData; font.pixelSize: 12; font.weight: Font.DemiBold; color: win.tab === index ? Theme.primary : Theme.inkMuted }
                    }
                    // Picking a tab closes the page that is open.
                    Hit { anchors.margins: 6; radius: Theme.radius; onClicked: parent.pick() }
                }
            }
        }
        MiniSessionBar { anchors.bottom: parent.bottom; width: parent.width }
    }

    // ---- full-screen flows ----
    StackView {
        id: stack
        anchors.fill: parent
        visible: depth > 0 || busy
        pushEnter: Transition {
            ParallelAnimation {
                NumberAnimation { property: "x"; from: Theme.reduceMotion ? 0 : 24; to: 0; duration: Theme.durScreen; easing.type: Easing.OutCubic }
                NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.durScreen }
            }
        }
        pushExit: Transition { PauseAnimation { duration: Theme.durScreen } }
        popEnter: Transition { PauseAnimation { duration: Theme.durScreen } }
        popExit: Transition { NumberAnimation { property: "opacity"; from: 1; to: 0; duration: Theme.durScreen } }
        replaceEnter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.durScreen } }
        replaceExit: Transition { PauseAnimation { duration: Theme.durScreen } }
    }

    // ---- bottom sheets; centred dialogs from 600 dp wide (DW-5) ----
    Item { id: sheetLayer; anchors.fill: parent; z: 20 }

    // ---- snackbar: above the bottom controls, 4 s, with an action (G12).
    // With a rail: bottom-left of the content area, at most 480 wide (DW-2). ----
    Rectangle {
        id: snack
        property string text: ""
        property string action: ""
        property var callback: null
        visible: false
        z: 30
        // The footer of the page in front, so the snackbar never covers its button.
        readonly property int footerH: {
            const loader = tabLoaders.count > 0 ? tabLoaders.itemAt(win.tab) : null
            const front = stack.depth > 0 ? stack.currentItem : (loader ? loader.item : null)
            return front && front.footerHeight !== undefined ? front.footerHeight : 0
        }
        readonly property int railW: win.railShown ? rail.width : 0
        x: win.compact ? Theme.l : railW + Theme.xl
        width: win.compact ? parent.width - 2 * Theme.l : Math.min(480, parent.width - railW - 2 * Theme.xl)
        anchors { bottom: parent.bottom; bottomMargin: win.compact ? 84 : (footerH > 0 ? footerH + Theme.s : Theme.xl) }
        height: Math.max(Theme.tapPrimary, snackText.implicitHeight + 2 * Theme.s)
        radius: Theme.radius
        color: Theme.inverse
        Txt {
            id: snackText
            anchors { left: parent.left; leftMargin: Theme.l; right: snackBtn.visible ? snackBtn.left : parent.right; rightMargin: Theme.s; verticalCenter: parent.verticalCenter }
            text: snack.text; color: Theme.inkOnInverse; kind: "label"
        }
        MouseArea { anchors.fill: parent; onClicked: snack.visible = false }
        Rectangle {
            id: snackBtn
            visible: snack.action !== ""
            anchors { right: parent.right; rightMargin: Theme.s; verticalCenter: parent.verticalCenter }
            width: snackBtnText.implicitWidth + 2 * Theme.m; height: Theme.tap; radius: height / 2
            color: "transparent"
            Accessible.role: Accessible.Button
            Accessible.name: snack.action
            function act() { snack.visible = false; if (snack.callback) snack.callback() }
            activeFocusOnTab: visible
            Keys.onReturnPressed: act()
            Keys.onEnterPressed: act()
            Keys.onSpacePressed: act()
            FocusRing {}
            Text { id: snackBtnText; anchors.centerIn: parent; text: snack.action; color: Theme.inverseAction; font.pixelSize: 14; font.weight: Font.Bold }
            Hit { onClicked: parent.act() }
        }
        Timer { id: snackTimer; interval: 4000; onTriggered: snack.visible = false }
    }
}
