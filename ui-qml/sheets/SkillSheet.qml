import QtQuick

// Everything one skill got (YU-2, arc42 §8.6.1): work, strength, endurance,
// stretching, limits and pain. Every number is derived from the log.
// With the game off the same sheet shows without level and XP.
//
//   Nav.sheet("SkillSheet", {skill: "Legs"})
Sheet {
    id: root
    property string skill: "Legs"
    property var d: { App.rev; return GameVM.skill(skill) }
    readonly property bool game: App.gameOn
    readonly property bool bodyPart: d.body === true
    readonly property bool soon: d.fading === true || d.fadesInDays > 0
    title: game ? skill + " · level " + d.level : skill

    function statusKind(s) { return s === "below" ? "below" : s === "above" ? "above" : "ok" }

    BodyMap {
        visible: root.bodyPart
        anchors.horizontalCenter: parent.horizontalCenter
        width: Math.min(parent.width, 220)
        only: root.skill; interactive: false; labels: false
    }

    // ---- level (game on) ----
    Column {
        visible: root.game
        width: parent.width; spacing: Theme.xs
        Item {
            width: parent.width; height: Math.max(next.implicitHeight, fadeBadge.height)
            Txt {
                id: next
                width: parent.width - (fadeBadge.visible ? fadeBadge.width + Theme.s : 0)
                kind: "label"; muted: true
                text: (root.d.fading ? "Fading now — train it this week"
                     : root.d.fadesInDays > 0 ? "Fading in " + root.d.fadesInDays + (root.d.fadesInDays === 1 ? " day" : " days") + " — train it this week"
                     : root.d.toNext + " " + root.d.unit + " to level " + (root.d.level + 1))
                     + (root.d.comeback ? " · comeback ×2" : "")
            }
            Badge { id: fadeBadge; visible: root.soon; anchors.right: parent.right; text: "FADING" }
        }
        Bar { value: root.d.progress; kind: root.soon ? "fade" : "xp" }
        Txt { kind: "caption"; muted: true; text: root.d.xp + " of " + root.d.cost + " XP" }
    }

    // ---- this week ----
    Txt { kind: "over"; text: "This week" }
    StatRow {
        stats: {
            const w = root.d.week || {}
            const out = root.bodyPart ? [{value: w.sets, label: "sets"}, {value: w.sessions, label: "sessions"}]
                      : root.skill === "Mobility" ? [{value: w.minutes, label: "minutes"}, {value: w.mornings + "/7", label: "mornings"}]
                      : [{value: w.minutes, label: "minutes"}, {value: w.sessions, label: "sessions"}]
            if (root.game) out.push({value: "+" + w.xp, label: "XP"})
            return out
        }
    }
    // Per muscle against its weekly target. Status colours live here, away from the XP bar.
    Repeater {
        model: root.d.muscles || []
        Item {
            required property var modelData
            width: parent.width; height: 28
            Txt { id: mName; width: 112; kind: "label"; text: modelData.name; elide: Text.ElideRight; wrapMode: Text.NoWrap; anchors.verticalCenter: parent.verticalCenter }
            Bar {
                anchors { left: mName.right; right: mNum.left; rightMargin: Theme.s; verticalCenter: parent.verticalCenter }
                value: modelData.sets / Math.max(1, modelData.high); kind: root.statusKind(modelData.status)
            }
            Txt { id: mNum; width: 30; kind: "label"; horizontalAlignment: Text.AlignRight; text: modelData.sets; anchors { right: mTag.left; rightMargin: Theme.s; verticalCenter: parent.verticalCenter } }
            StatusBadge { id: mTag; width: 76; status: modelData.status; anchors { right: parent.right; verticalCenter: parent.verticalCenter } }
        }
    }
    Txt {
        visible: root.bodyPart
        width: parent.width; kind: "caption"; muted: true
        text: "Sets against your program's weekly target. One set can count for several muscles; helper work counts ½."
    }
    Txt {
        visible: root.bodyPart
        width: parent.width; kind: "label"; rich: true
        text: root.d.last ? "Last trained: <b>" + root.d.last.date + " · " + root.d.last.title + "</b> (" + root.d.last.ago + ")"
                          : "Not trained yet."
    }
    Repeater {   // Stamina: this week's sessions
        model: root.d.entries || []
        ListRow { required property var modelData; title: modelData.title + " · " + modelData.date; value: modelData.text }
    }

    // ---- 4 weeks ----
    Txt { kind: "over"; text: root.bodyPart ? "Sets per week" : "Minutes per week" }
    WeekBars { values: root.d.weeks || [0, 0, 0, 0]; unit: root.d.weeksUnit || "" }

    // ---- strength ----
    Txt { kind: "over"; visible: (root.d.lifts || []).length > 0; text: "Strength · estimated 1RM, 4 weeks" }
    Repeater {
        model: root.d.lifts || []
        ListRow {
            required property var modelData
            title: modelData.name
            value: modelData.text + " (" + modelData.change + ")"
            trailing: Sparkline { values: modelData.values; width: 64 }
        }
    }

    // ---- endurance ----
    Txt { kind: "over"; visible: (root.d.holds || []).length > 0; text: "Endurance" }
    Repeater {
        model: root.d.holds || []
        ListRow { required property var modelData; title: modelData.name; value: modelData.text }
    }

    // ---- Stamina: kinds and tests · Mobility: reach ----
    Txt { kind: "over"; visible: (root.d.kinds || []).length > 0; text: "By kind, 4 weeks" }
    Repeater {
        model: root.d.kinds || []
        ListRow { required property var modelData; title: modelData.name; value: modelData.minutes + " min" }
    }
    Txt { kind: "over"; visible: root.skill === "Stamina"; text: "Program and test" }
    ListRow {
        visible: root.skill === "Stamina"
        title: "Cardio program"; chevron: true
        onClicked: { root.close(); Nav.open("CardioProgram") }
    }
    Repeater {
        model: root.d.tests || []
        ListRow { required property var modelData; title: modelData.name; value: modelData.text }
    }
    Txt { kind: "over"; visible: (root.d.reach || []).length > 0; text: "Reach test (hand gap, lower = better)" }
    Repeater {
        model: root.d.reach || []
        ListRow {
            required property var modelData
            title: modelData.name; value: modelData.text
            trailing: Sparkline { values: modelData.values; width: 64 }
        }
    }

    // ---- mobility for this area ----
    Txt { kind: "over"; visible: root.bodyPart && (root.d.stretches || "") !== ""; text: "Mobility for this area" }
    Txt { visible: root.bodyPart && (root.d.stretches || "") !== ""; width: parent.width; kind: "label"; text: root.d.stretches || "" }

    // ---- limits ----
    Txt { kind: "over"; visible: (root.d.limits || []).length > 0; text: "Limits" }
    Repeater {
        model: root.d.limits || []
        ListRow {
            required property var modelData
            title: modelData.label + " · stage " + modelData.stage
            subtitle: modelData.text; chevron: true
            onClicked: { root.close(); Nav.open("Limits") }
        }
    }

    // ---- pain & joints ----
    Txt { kind: "over"; visible: root.bodyPart; text: "Pain & joints" }
    Repeater {
        model: root.d.joints || []
        ListRow {
            required property var modelData
            title: modelData.label + (modelData.stage > 0 ? " · stage " + modelData.stage : "")
                 + (modelData.lowered ? " (lowered from " + modelData.baseStage + " for 2 weeks)" : "")
            subtitle: modelData.last + (modelData.redFlag ? " · red flag: see a professional" : "")
            trailing: Sparkline { visible: modelData.levels.length > 1; values: modelData.levels; width: 56; line: Theme.inkMuted }
        }
    }
    Txt {
        visible: root.bodyPart && (root.d.joints || []).length === 0
        width: parent.width; kind: "label"; muted: true
        text: "No pain reported for " + (root.d.jointNames || []).join(", ").toLowerCase() + "."
    }
    Btn {
        visible: root.bodyPart
        kind: "tonal"; text: "Report a flare-up"
        onClicked: { const j = (root.d.jointNames || [])[0] || ""; root.close(); Nav.open("FlareUp", {joint: j}) }
    }

    // ---- recent ----
    Txt { kind: "over"; visible: (root.d.recent || []).length > 0; text: "Recent" }
    Repeater {
        model: root.d.recent || []
        ListRow { required property var modelData; title: modelData.date + " · " + modelData.title; value: modelData.text }
    }

    footer: [
        PrimaryButton {
            visible: root.bodyPart
            text: root.soon ? "TRAIN " + root.skill.toUpperCase() + " NOW" : "TRAIN NOW"
            onClicked: { const s = root.skill; root.close(); Nav.open("TrainNow", {focus: s}) }
        },
        Btn { kind: root.bodyPart ? "secondary" : "primary"; fill: true; text: root.bodyPart ? "Close" : "CLOSE"; onClicked: root.close() }
    ]
}
