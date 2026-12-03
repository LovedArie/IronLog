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
    readonly property bool wide: width >= Theme.wideAt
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
        const obj = comp.createObject(sheetLayer, props)
        if (obj) { sheets.push(obj); sheetsChanged() }
        return obj
    }
    function closeSheet(sheet) {
        const target = sheet || sheets[sheets.length - 1]
        const i = sheets.indexOf(target)
        if (i < 0) return
        sheets.splice(i, 1); sheetsChanged()
        if (typeof target.closed === "function") target.closed()
        target.destroy()
    }
    function showSnack(text, action, callback) {
        snack.text = text; snack.action = action; snack.callback = callback
        snack.visible = true; snackTimer.restart()
    }

    // Off at the root (Today, nothing open): the shortcut would swallow Android's
    // back key there, and the app could never be left with it (docs/ANDROID.md).
    Shortcut { sequences: ["Esc", "Back"]; enabled: win.sheets.length > 0 || stack.depth > 0 || win.tab !== 0; onActivated: win.back() }
    Shortcut { sequences: [StandardKey.Undo]; enabled: App.canUndo; onActivated: App.undo() }
    Shortcut { sequences: [StandardKey.Redo]; enabled: App.canRedo; onActivated: App.redo() }
    // Android's back button arrives as a close request: sheet → flow → Today → leave.
    onClosing: close => { if (sheets.length > 0 || stack.depth > 0 || tab !== 0) { close.accepted = false; win.back() } }

    // ---- tabs ----
    Item {
        id: pages
        anchors { fill: parent; leftMargin: win.wide ? rail.width : 0; bottomMargin: win.wide ? 0 : bottomBar.height }
        Repeater {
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
        visible: !win.wide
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
                        Column {
                            anchors.centerIn: parent; spacing: 2
                            TabIcon { anchors.horizontalCenter: parent.horizontalCenter; name: modelData.toLowerCase(); color: win.tab === index ? Theme.primary : Theme.inkMuted }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData; font.pixelSize: 12; font.weight: Font.DemiBold; color: win.tab === index ? Theme.primary : Theme.inkMuted }
                        }
                        MouseArea { anchors.fill: parent; onClicked: win.tab = index }
                    }
                }
            }
        }
    }

    // Left rail on wide windows (≥ 840 dp).
    Rectangle {
        id: rail
        visible: win.wide
        width: 96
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
                    Column {
                        anchors.centerIn: parent; spacing: 2
                        TabIcon { anchors.horizontalCenter: parent.horizontalCenter; name: modelData.toLowerCase(); color: win.tab === index ? Theme.primary : Theme.inkMuted }
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData; font.pixelSize: 12; font.weight: Font.DemiBold; color: win.tab === index ? Theme.primary : Theme.inkMuted }
                    }
                    MouseArea { anchors.fill: parent; onClicked: win.tab = index }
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

    // ---- bottom sheets ----
    Item { id: sheetLayer; anchors.fill: parent; z: 20 }

    // ---- snackbar: above the bottom controls, 4 s, with an action (G12) ----
    Rectangle {
        id: snack
        property string text: ""
        property string action: ""
        property var callback: null
        visible: false
        z: 30
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: Theme.l; bottomMargin: 84 }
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
            Text { id: snackBtnText; anchors.centerIn: parent; text: snack.action; color: Theme.inverseAction; font.pixelSize: 14; font.weight: Font.Bold }
            MouseArea { anchors.fill: parent; onClicked: { snack.visible = false; if (snack.callback) snack.callback() } }
        }
        Timer { id: snackTimer; interval: 4000; onTriggered: snack.visible = false }
    }
}
