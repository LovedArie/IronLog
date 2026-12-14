import QtQuick

// PR-4 Photos: check-in photos by day — front, side, back.
// The screen opens behind a COVER and covers itself again when the app
// loses focus. The cover is not a lock: it only keeps the pictures off the
// screen until you ask for them.
AppScreen {
    id: root
    page: true                                // keeps the rail on wide windows (UI spec DW-4)
    title: "Progress photos"
    property bool covered: true
    property var days: { App.watch(App.rev); return PhotoVM.days() }
    readonly property var poses: PhotoVM.poses()

    Connections {
        target: Qt.application
        function onStateChanged() { if (Qt.application.state !== Qt.ApplicationActive && !PhotoVM.picking) root.covered = true }
    }

    actions: Btn { kind: "text"; text: "Cover"; visible: !root.covered; onClicked: root.covered = true }

    // ---- covered ----
    Column {
        width: parent.width; spacing: Theme.m
        visible: root.covered
        topPadding: Theme.xxl
        Txt { width: parent.width; kind: "headline"; horizontalAlignment: Text.AlignHCenter; text: "Your photos are private" }
        Txt {
            width: parent.width; muted: true; horizontalAlignment: Text.AlignHCenter
            text: "Photos stay on this device, in a folder beside your log. They are never in the CSV export."
        }
        Txt {
            width: parent.width; kind: "caption"; muted: true; horizontalAlignment: Text.AlignHCenter
            text: "This cover keeps them off the screen until you ask. It is not a lock: anyone who can use this computer account can open the folder."
        }
        Txt {
            width: parent.width; kind: "label"; horizontalAlignment: Text.AlignHCenter
            text: PhotoVM.count() === 0 ? "No photos yet." : PhotoVM.count() + (PhotoVM.count() === 1 ? " photo · " : " photos · ") + PhotoVM.summary()
        }
    }

    // ---- shown ----
    Column {
        width: parent.width; spacing: Theme.m
        visible: !root.covered

        EmptyState {
            visible: root.days.length === 0
            text: "No photos yet. Take front, side and back once a week: same spot, same light, same time of day."
        }

        Repeater {
            model: root.covered ? [] : root.days      // nothing is loaded while covered
            Card {
                id: dayCard
                required property var modelData
                Txt { width: parent.width; kind: "title"; text: dayCard.modelData.week + " · " + dayCard.modelData.label }
                Row {
                    id: thumbs
                    width: parent.width; spacing: Theme.s
                    Repeater {
                        model: root.poses
                        Column {
                            id: slot
                            required property string modelData
                            readonly property var photo: dayCard.modelData[modelData]
                            width: (thumbs.width - 2 * Theme.s) / 3
                            spacing: Theme.xs
                            Rectangle {
                                width: parent.width; height: width * 4 / 3
                                radius: Theme.s; color: Theme.surfaceVariant; clip: true
                                Accessible.role: Accessible.Button
                                Accessible.name: slot.modelData + (slot.photo.id ? " photo, " + dayCard.modelData.label : ": add a photo")
                                Image {
                                    anchors.fill: parent
                                    visible: !!slot.photo.id && !slot.photo.missing
                                    source: slot.photo.id ? slot.photo.preview : ""
                                    fillMode: Image.PreserveAspectCrop
                                    asynchronous: true; cache: false
                                }
                                Txt {
                                    anchors.centerIn: parent; width: parent.width - Theme.s
                                    horizontalAlignment: Text.AlignHCenter; kind: "caption"; muted: true
                                    visible: !slot.photo.id || slot.photo.missing
                                    text: slot.photo.id ? "File missing" : "+ Add"
                                }
                                Hit {
                                    onClicked: {
                                        if (slot.photo.id) Nav.sheet("PhotoSheet", {photo: slot.photo, heading: dayCard.modelData.label})
                                        else Nav.open("PhotoCapture", {iso: dayCard.modelData.iso, pose: slot.modelData})
                                    }
                                }
                            }
                            Txt {
                                width: parent.width; kind: "caption"; muted: true; horizontalAlignment: Text.AlignHCenter
                                text: slot.modelData.charAt(0).toUpperCase() + slot.modelData.slice(1)
                            }
                        }
                    }
                }
            }
        }

        Txt {
            width: parent.width; kind: "caption"; muted: true
            text: "Photos stay on this device. They are never in the CSV export."
        }
    }

    footer: [
        PrimaryButton {
            text: root.covered ? "SHOW PHOTOS" : "ADD PHOTOS"
            onClicked: { if (root.covered) root.covered = false; else Nav.open("PhotoCapture", {}) }
        },
        Btn {
            visible: !root.covered && root.days.length > 1
            fill: true; text: "Compare two days"
            onClicked: Nav.open("PhotoCompare", {})
        }
    ]
}
