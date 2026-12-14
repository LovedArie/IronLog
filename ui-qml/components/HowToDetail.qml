import QtQuick

// How to do an exercise (UI spec TN-9, ADR-025): clip, start → end picture
// with the numbered dots of the form check, the form check itself (back,
// stance, feet, what to tighten, what to avoid; ADR-037) with its own
// pictures when they exist, muscles (always named in words too), three cues. Shown in the how-to
// sheet, and in the side pane of Today's plan on a wide window.
Column {
    id: root
    property string exerciseId: ""
    readonly property var ex: App.exercise(exerciseId)
    readonly property url clip: App.rev >= 0 ? App.clipUrl(exerciseId) : ""
    readonly property bool hasClip: App.hasMultimedia && String(clip) !== ""
    width: parent ? parent.width : 0
    spacing: Theme.m
    // The clip (muted, loops; Reduce motion → paused with a Play button).
    Item {
        visible: root.hasClip
        width: parent.width; height: clipView.height
        ClipView { id: clipView; exerciseId: root.exerciseId; width: Math.min(parent.width, 300); anchors.horizontalCenter: parent.horizontalCenter }
    }

    Txt { kind: "over"; text: "START → END"; visible: root.ex.hasPicture === true }
    HowImage { exerciseId: root.exerciseId; visible: root.ex.hasPicture === true; fallbackText: root.ex.name; marks: root.ex.form || [] }

    Txt { kind: "over"; text: "FORM CHECK"; visible: (root.ex.form || []).length > 0 }
    Repeater {
        model: [{view: "form", label: "Another view: stance, feet, knees, elbows"},
                {view: "avoid", label: "The usual mistake, and the right way"}]
        Column {
            required property var modelData
            width: root.width; spacing: Theme.xs
            visible: extra.hasPicture
            HowImage { id: extra; exerciseId: root.exerciseId; view: parent.modelData.view }
            Txt { width: parent.width; kind: "caption"; muted: true; text: parent.modelData.label }
        }
    }
    FormChecks { points: root.ex.form || []; numbered: root.ex.hasPicture === true }

    // What a good rep feels like, and what it must not feel like.
    Txt { kind: "over"; text: "WHAT YOU SHOULD FEEL"; visible: (root.ex.feel || []).length + (root.ex.notFeel || []).length > 0 }
    FeelChecks { feel: root.ex.feel || []; notFeel: root.ex.notFeel || [] }

    Txt { kind: "over"; text: "MUSCLES"; visible: root.ex.main.length + root.ex.helpers.length > 0 }
    MuscleDiagram {
        visible: root.ex.hasDiagram === true
        exerciseId: root.exerciseId
        showLegend: false
    }
    Txt {
        visible: root.ex.hasDiagram !== true && root.ex.main.length + root.ex.helpers.length > 0
        width: parent.width; kind: "label"; muted: true
        text: "No muscle diagram yet. Names below."
    }
    Column {
        width: parent.width; spacing: 2
        Row {
            spacing: 6; visible: root.ex.main.length > 0
            Rectangle { width: 10; height: 10; radius: 5; color: Theme.muscleMain; anchors.verticalCenter: parent.verticalCenter }
            Txt { kind: "label"; rich: true; text: "<b>Main:</b> " + root.ex.main.join(", ") }
        }
        Row {
            spacing: 6; visible: root.ex.helpers.length > 0
            Rectangle { width: 10; height: 10; radius: 5; color: Theme.muscleHelper; anchors.verticalCenter: parent.verticalCenter }
            Txt { kind: "label"; rich: true; text: "<b>Helps:</b> " + root.ex.helpers.join(", ") }
        }
    }

    Txt { kind: "over"; text: "HOW TO"; visible: root.ex.cues.length > 0 }
    Repeater {
        model: root.ex.cues
        Row {
            required property string modelData
            required property int index
            width: parent.width; spacing: Theme.s
            Txt { width: 18; muted: true; text: (parent.index + 1) + "." }
            Txt { width: parent.width - 18 - Theme.s; text: parent.modelData }
        }
    }
    Txt {
        visible: (root.ex.why || "") !== ""
        width: parent.width; kind: "caption"; muted: true
        text: "Why it's in your plan: " + (root.ex.why || "")
    }
}
