import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs

// PR-6 Capture, desktop form: there is no camera here, so a photo is picked
// from a file. The app keeps its own copy. Last time's photo of the same
// pose is laid over the new one as a "ghost", to check you stood the same way.
//   Nav.open("PhotoCapture")  ·  Nav.open("PhotoCapture", {iso: "2026-11-22", pose: "side"})
AppScreen {
    id: root
    property string iso: App.today
    property string pose: "front"
    property string error: ""
    readonly property var poses: PhotoVM.poses()
    readonly property int step: Math.max(0, poses.indexOf(pose))
    readonly property string poseName: pose.charAt(0).toUpperCase() + pose.slice(1)
    // This day's photo of the pose (if any) and the one before it.
    property var mine: { App.watch(App.rev); return PhotoVM.latest(root.pose, App.addDays(root.iso, 1)) }
    readonly property bool have: !!mine.id && mine.iso === root.iso
    property var ghost: { App.watch(App.rev); return PhotoVM.latest(root.pose, root.iso) }

    closeIcon: true
    title: poseName + " · " + (step + 1) + " of " + poses.length
    subtitle: App.dayMonthLabel(iso)

    FileDialog {
        id: picker
        title: "Choose the " + root.pose + " photo"
        currentFolder: PhotoVM.picturesFolder()
        nameFilters: ["Pictures (*.jpg *.jpeg *.png *.webp *.bmp)"]
        onAccepted: {
            PhotoVM.picking = false
            const result = PhotoVM.importPhoto(selectedFile, root.pose, root.iso)
            root.error = result.ok ? "" : result.error
            if (result.ok) Nav.snack(root.poseName + " photo added", "Undo", () => App.undo())
        }
        onRejected: PhotoVM.picking = false
    }

    Rectangle {
        id: frame
        width: Math.min(parent.width, 360); height: width * 4 / 3
        anchors.horizontalCenter: parent.horizontalCenter
        radius: Theme.radius; color: Theme.surfaceVariant; clip: true
        Image {
            anchors.fill: parent
            visible: root.have
            source: root.have ? root.mine.url : ""
            fillMode: Image.PreserveAspectCrop
            asynchronous: true; cache: false
        }
        Image {
            anchors.fill: parent
            visible: !!root.ghost.id
            source: root.ghost.id ? root.ghost.url : ""
            opacity: ghostSlider.value
            fillMode: Image.PreserveAspectCrop
            asynchronous: true; cache: false
        }
        Txt {
            anchors.centerIn: parent; width: parent.width - 2 * Theme.l
            horizontalAlignment: Text.AlignHCenter; muted: true
            visible: !root.have && !root.ghost.id
            text: "No " + root.pose + " photo for this day yet."
        }
    }

    Item {
        width: parent.width; height: Theme.tap
        visible: !!root.ghost.id
        Txt { id: ghostLabel; anchors.verticalCenter: parent.verticalCenter; kind: "label"; text: "Ghost of " + (root.ghost.label || "") }
        Slider {
            id: ghostSlider
            anchors { left: ghostLabel.right; leftMargin: Theme.m; right: ghostValue.left; rightMargin: Theme.s; verticalCenter: parent.verticalCenter }
            from: 0; to: 1; value: 0.35; stepSize: 0.05
            Accessible.name: "Ghost strength"
        }
        Txt { id: ghostValue; anchors { right: parent.right; verticalCenter: parent.verticalCenter } width: 44; horizontalAlignment: Text.AlignRight; kind: "label"; text: Math.round(ghostSlider.value * 100) + " %" }
    }

    Row {
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: Theme.s
        Repeater {
            model: root.poses
            Chip {
                required property string modelData
                text: modelData.charAt(0).toUpperCase() + modelData.slice(1)
                checked: root.pose === modelData
                onClicked: { root.pose = modelData; root.error = "" }
            }
        }
    }

    Txt {
        width: parent.width; visible: root.error !== ""
        color: Theme.danger; font.weight: Font.DemiBold
        text: "▲ " + root.error
    }
    Txt {
        width: parent.width; kind: "caption"; muted: true; horizontalAlignment: Text.AlignHCenter
        text: "The app keeps its own copy. Photos stay on this device."
    }

    footer: [
        PrimaryButton {
            text: root.have ? "REPLACE WITH ANOTHER PICTURE" : "CHOOSE A PICTURE"
            onClicked: { PhotoVM.picking = true; picker.open() }
        },
        Btn {
            fill: true
            text: root.have && root.step < root.poses.length - 1 ? "Next: " + root.poses[root.step + 1] : "Done"
            onClicked: {
                if (root.have && root.step < root.poses.length - 1) { root.pose = root.poses[root.step + 1]; root.error = "" }
                else root.goBack()
            }
        }
    ]
}
