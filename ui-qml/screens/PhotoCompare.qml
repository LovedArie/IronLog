import QtQuick

// PR-7 Compare: two days of the same pose, with a slider (drag the line) or
// side by side, and the weight and waist of both days.
AppScreen {
    id: root
    page: true                                // keeps the rail on wide windows (UI spec DW-4)
    title: "Compare"
    property var days: { App.watch(App.rev); return PhotoVM.days() }          // newest first
    readonly property var oldestFirst: days.slice().reverse()
    property string isoA: days.length > 0 ? days[days.length - 1].iso : ""
    property string isoB: days.length > 0 ? days[0].iso : ""
    property string pose: "front"
    property int mode: 0                                           // 0 slider · 1 side by side
    property var pair: { App.watch(App.rev); return PhotoVM.compare(root.isoA, root.isoB, root.pose) }
    readonly property bool hasA: !!pair.a.id && !pair.a.missing
    readonly property bool hasB: !!pair.b.id && !pair.b.missing

    Connections {
        target: Qt.application
        function onStateChanged() { if (Qt.application.state !== Qt.ApplicationActive) Nav.back() }   // back behind the cover
    }

    Repeater {
        model: [{name: "Before", key: "A"}, {name: "After", key: "B"}]
        Column {
            id: pickerRow
            required property var modelData
            width: parent.width; spacing: Theme.xs
            Txt { kind: "over"; text: pickerRow.modelData.name }
            Flickable {
                width: parent.width; height: Theme.tap
                contentWidth: dayChips.width
                flickableDirection: Flickable.HorizontalFlick
                boundsBehavior: Flickable.StopAtBounds
                clip: true
                Row {
                    id: dayChips
                    spacing: Theme.s
                    Repeater {
                        model: root.oldestFirst
                        Chip {
                            required property var modelData
                            text: modelData.week + " · " + App.dayLabel(modelData.iso)
                            checked: (pickerRow.modelData.key === "A" ? root.isoA : root.isoB) === modelData.iso
                            onClicked: { if (pickerRow.modelData.key === "A") root.isoA = modelData.iso; else root.isoB = modelData.iso }
                        }
                    }
                }
            }
        }
    }

    // ---- slider: "before" on the left of the line, "after" on the right ----
    Rectangle {
        id: frame
        visible: root.mode === 0
        width: Math.min(parent.width, 360); height: width * 4 / 3
        anchors.horizontalCenter: parent.horizontalCenter
        radius: Theme.radius; color: Theme.surfaceVariant; clip: true
        property real split: 0.5
        Image {
            anchors.fill: parent
            visible: root.hasB; source: root.hasB ? root.pair.b.url : ""
            fillMode: Image.PreserveAspectCrop; asynchronous: true; cache: false
        }
        Item {
            width: frame.width * frame.split; height: frame.height; clip: true
            Rectangle { width: frame.width; height: frame.height; color: Theme.surfaceVariant; visible: !root.hasA }
            Image {
                width: frame.width; height: frame.height
                visible: root.hasA; source: root.hasA ? root.pair.a.url : ""
                fillMode: Image.PreserveAspectCrop; asynchronous: true; cache: false
            }
        }
        Txt { x: Theme.s; y: Theme.s; kind: "caption"; text: root.hasA ? "Before" : "No " + root.pose + " photo"; color: root.hasA ? "#FFFFFF" : Theme.inkMuted; style: Text.Outline; styleColor: root.hasA ? "#000000" : "transparent" }
        Txt { anchors { right: parent.right; rightMargin: Theme.s } y: Theme.s; kind: "caption"; text: root.hasB ? "After" : "No " + root.pose + " photo"; color: root.hasB ? "#FFFFFF" : Theme.inkMuted; style: Text.Outline; styleColor: root.hasB ? "#000000" : "transparent" }
        Rectangle {
            id: handle
            x: frame.width * frame.split - width / 2
            width: 4; height: frame.height; color: "#FFFFFF"
            border.width: 1; border.color: "#000000"
            Rectangle {
                anchors.centerIn: parent; width: 36; height: 36; radius: 18
                color: "#FFFFFF"; border.width: 1; border.color: "#000000"
                Text { anchors.centerIn: parent; text: "⇆"; color: "#000000"; font.pixelSize: 18 }
            }
        }
        MouseArea {
            anchors.fill: parent
            preventStealing: true
            function move(mx) { frame.split = Math.max(0.02, Math.min(0.98, mx / frame.width)) }
            onPressed: mouse => move(mouse.x)
            onPositionChanged: mouse => move(mouse.x)
        }
        Accessible.role: Accessible.Slider
        Accessible.name: "Compare slider"
        focus: true
        Keys.onLeftPressed: split = Math.max(0.02, split - 0.05)
        Keys.onRightPressed: split = Math.min(0.98, split + 0.05)
    }

    // ---- side by side ----
    Row {
        id: pairRow
        visible: root.mode === 1
        width: parent.width; spacing: Theme.s
        Repeater {
            model: [root.pair.a, root.pair.b]
            Column {
                id: half
                required property var modelData
                required property int index
                width: (pairRow.width - Theme.s) / 2; spacing: Theme.xs
                Rectangle {
                    width: parent.width; height: width * 4 / 3
                    radius: Theme.s; color: Theme.surfaceVariant; clip: true
                    Image {
                        anchors.fill: parent
                        visible: !!half.modelData.id && !half.modelData.missing
                        source: visible ? half.modelData.url : ""
                        fillMode: Image.PreserveAspectCrop; asynchronous: true; cache: false
                    }
                    Txt {
                        anchors.centerIn: parent; width: parent.width - Theme.s; horizontalAlignment: Text.AlignHCenter
                        kind: "caption"; muted: true
                        visible: !half.modelData.id || half.modelData.missing
                        text: "No " + root.pose + " photo"
                    }
                }
                Txt { width: parent.width; kind: "caption"; muted: true; horizontalAlignment: Text.AlignHCenter; text: (half.index === 0 ? "Before · " : "After · ") + half.modelData.label }
            }
        }
    }

    Segmented { labels: ["Slider", "Side by side"]; index: root.mode; onPicked: i => root.mode = i }

    Row {
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: Theme.s
        Repeater {
            model: PhotoVM.poses()
            Chip {
                required property string modelData
                text: modelData.charAt(0).toUpperCase() + modelData.slice(1)
                checked: root.pose === modelData
                onClicked: root.pose = modelData
            }
        }
    }

    Card {
        spacing: 0
        Item {
            width: parent.width; height: 28
            Txt { x: parent.width * 0.3; width: parent.width * 0.35; kind: "caption"; muted: true; text: root.pair.a.label }
            Txt { x: parent.width * 0.65; width: parent.width * 0.35; kind: "caption"; muted: true; text: root.pair.b.label }
        }
        Repeater {
            model: [{name: "Weight", key: "weight"}, {name: "Waist", key: "waist"}]
            Item {
                required property var modelData
                width: parent.width; height: 36
                Rectangle { width: parent.width; height: 1; color: Theme.surfaceVariant }
                Txt { anchors.verticalCenter: parent.verticalCenter; width: parent.width * 0.3; kind: "label"; text: parent.modelData.name }
                Txt { anchors.verticalCenter: parent.verticalCenter; x: parent.width * 0.3; width: parent.width * 0.35; text: root.pair.a[parent.modelData.key] }
                Txt { anchors.verticalCenter: parent.verticalCenter; x: parent.width * 0.65; width: parent.width * 0.35; text: root.pair.b[parent.modelData.key] }
            }
        }
    }
}
