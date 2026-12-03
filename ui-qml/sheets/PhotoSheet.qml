import QtQuick

// One progress photo, large, with Delete (undoable).
//   Nav.sheet("PhotoSheet", {photo: {id, url, pose…}, heading: "Sun 22 Nov"})
Sheet {
    id: root
    property var photo: ({})
    property string heading: ""
    readonly property string poseName: photo.pose ? photo.pose.charAt(0).toUpperCase() + photo.pose.slice(1) : "Photo"
    title: poseName + " · " + heading

    Rectangle {
        width: parent.width; height: Math.min(width * 4 / 3, 460)
        radius: Theme.s; color: Theme.surfaceVariant; clip: true
        Image {
            anchors.fill: parent
            source: root.photo.url || ""
            fillMode: Image.PreserveAspectFit
            asynchronous: true; cache: false
        }
    }
    Btn {
        kind: "danger"; fill: true; text: "Delete this photo"
        onClicked: {
            const ok = PhotoVM.deletePhoto(root.photo.id)
            root.close()
            if (ok) Nav.snack("Photo deleted", "Undo", () => App.undo())
        }
    }
    Txt {
        width: parent.width; kind: "caption"; muted: true
        text: "The picture file is removed for good the next time the app starts."
    }
    footer: PrimaryButton { text: "DONE"; onClicked: root.close() }
}
