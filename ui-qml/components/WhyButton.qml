import QtQuick

// "Why?" next to any number or choice the app made (shared pattern).
//   WhyButton { title: "Why 3 sets?"; lines: ["…", "…"]; source: "Your plan" }
Btn {
    property string title: "Why?"
    property var lines: []
    property string source: ""
    text: "Why?"
    kind: "outlined"
    onClicked: Nav.sheet("WhySheet", {title: title, lines: lines, source: source})
}
