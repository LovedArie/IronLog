import QtQuick

// Text in one of the type-scale styles: timer, display, headline, number,
// title, body, label, caption, over (small caps heading).
Text {
    property string kind: "body"
    property bool muted: false
    property bool rich: false          // allow <b>…</b>
    readonly property var _scale: ({
        timer: [56, 64, Font.Bold], display: [36, 44, Font.Bold], headline: [24, 32, Font.DemiBold],
        number: [22, 28, Font.Bold], title: [18, 24, Font.DemiBold], body: [16, 24, Font.Normal],
        label: [14, 20, Font.Medium], caption: [12, 16, Font.Normal], over: [12, 16, Font.Bold]
    })
    readonly property var _s: _scale[kind] || _scale.body
    color: muted || kind === "over" ? Theme.inkMuted : Theme.ink
    font.pixelSize: _s[0]
    font.weight: _s[2]
    lineHeight: _s[1]
    lineHeightMode: Text.FixedHeight
    font.capitalization: kind === "over" ? Font.AllUppercase : Font.MixedCase
    font.letterSpacing: kind === "over" ? 1 : 0
    wrapMode: Text.WordWrap
    textFormat: rich ? Text.StyledText : Text.PlainText
    verticalAlignment: Text.AlignVCenter
}
