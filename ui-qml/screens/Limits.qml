import QtQuick

// YU-7 Body limitations: which joint needs care, its side and stage.
// Every plan stays inside the stage; nothing overrides that.
AppScreen {
    id: root
    page: true                                // keeps the rail on wide windows (UI spec DW-4)
    title: "Body limitations"
    property var lims: App.rev >= 0 ? BodyVM.limitations() : []
    property var flagged: App.rev >= 0 ? BodyVM.redFlags() : []
    property var free: App.rev >= 0 ? BodyVM.freeJoints() : []

    Txt {
        width: parent.width; muted: true
        text: "Tell IronLog which joint needs care. Every plan stays inside its stage. Nothing overrides that. "
            + "Start low: the app offers a step up after 2 good weeks."
    }
    Repeater {
        model: root.flagged
        Card {
            required property string modelData
            accent: "alert"
            Txt { width: parent.width; kind: "title"; text: modelData + ": red flag" }
            Txt {
                width: parent.width; kind: "label"
                text: "Exercises that load it are out of your plans. After a doctor or physio has checked it:"
            }
            Btn {
                text: "Cleared by a professional"
                onClicked: {
                    BodyVM.clearRedFlag(modelData)
                    Nav.snack(modelData + " is back in your plans", "Undo", function() { App.undo() })
                }
            }
        }
    }
    Repeater {
        model: root.lims
        LimitationCard { required property var modelData; lim: modelData }
    }
    Card {
        visible: root.lims.length === 0
        Txt { width: parent.width; muted: true; text: "No limitations set." }
    }
    Card {
        visible: root.free.length > 0
        Txt { width: parent.width; kind: "over"; text: "Add a joint" }
        Flow {
            width: parent.width; spacing: Theme.s
            Repeater {
                model: root.free
                Chip {
                    required property string modelData
                    text: "+ " + modelData
                    Accessible.name: "Add " + modelData
                    onClicked: BodyVM.add(modelData)
                }
            }
        }
        Txt { width: parent.width; kind: "caption"; muted: true; text: "New joints start at stage 1, the most careful." }
    }
    Card {
        accent: "info"
        Txt { width: parent.width; kind: "title"; text: "Before you start" }
        Txt {
            width: parent.width; kind: "label"
            text: "The PAR-Q+ is a free 7-question check. If any answer is yes, talk to a doctor or a qualified exercise professional first."
        }
        Btn { kind: "text"; text: "Open the PAR-Q+"; onClicked: Qt.openUrlExternally("https://doi.org/10.14288/hfjc.v12i4.295") }
    }
    Disclaimer {
        text: "General guidance, not medical advice. IronLog never diagnoses. It only uses what you tell it. "
            + "Red flags (swelling, locking, giving way…) → see a professional."
    }
}
