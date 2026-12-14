import QtQuick

// How to do an exercise (UI spec TN-9): the content is HowToDetail.
//   Nav.sheet("HowToSheet", {exerciseId: "boxsquat"})
Sheet {
    id: root
    property string exerciseId: ""
    title: detail.ex.name

    HowToDetail { id: detail; exerciseId: root.exerciseId }

    footer: PrimaryButton { text: "GOT IT"; onClicked: root.close() }
}