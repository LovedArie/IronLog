import QtQuick

// First run (ON-1…10). Placeholder until the real flow lands.
AppScreen {
    title: "Welcome to IronLog"
    showBack: false
    Txt { width: parent.width; text: "Set up your plan in a minute, or look around with sample data." }
    footer: [
        PrimaryButton { text: "Start"; onClicked: { App.setKv("onboarding.skipped", "1"); Nav.home(0) } },
        Btn { fill: true; kind: "secondary"; text: "Load sample data"; onClicked: { App.loadDemo(); Nav.home(0) } }
    ]
}
