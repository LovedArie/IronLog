pragma Singleton
import QtQuick

// Design system v1 (docs/research/ui-research.md). One place for every
// colour, size and duration, so screens can't drift apart.
QtObject {
    // Qt.styleHints.colorScheme: 0 unknown · 1 light · 2 dark
    readonly property bool dark: Prefs.theme === "dark" || (Prefs.theme === "system" && Qt.styleHints.colorScheme === 2)

    // ---- colour roles (light : dark) ----
    // Text roles are called ink* (the research's onSurface, onPrimary…): a QML
    // property can't start with "on" — that names a signal handler.
    readonly property color background: dark ? "#111316" : "#F7F8FA"
    readonly property color surface: dark ? "#1A1C1F" : "#FFFFFF"
    readonly property color surfaceVariant: dark ? "#2A2D32" : "#EDEFF3"
    readonly property color ink: dark ? "#E4E5E9" : "#1B1D21"
    readonly property color inkMuted: dark ? "#BFC3CC" : "#4A4E57"
    readonly property color outline: dark ? "#8B8F99" : "#767A84"
    readonly property color primary: dark ? "#9DB6FF" : "#2F5BD0"
    readonly property color inkOnPrimary: dark ? "#0B1E57" : "#FFFFFF"
    readonly property color series: dark ? "#5B82E8" : "#2F5BD0"
    readonly property color statusBelow: dark ? "#B97F00" : "#9A6B00"
    readonly property color statusOn: dark ? "#1A9E73" : "#00875F"
    readonly property color statusAbove: dark ? "#3A8FD3" : "#0072B2"
    readonly property color danger: dark ? "#DD5A35" : "#C4470A"
    readonly property color xp: dark ? "#B868A2" : "#A0457F"
    readonly property color fading: dark ? "#9A9EA7" : "#6B6F78"
    readonly property color scrim: dark ? "#99000000" : "#73000000"
    readonly property color inverse: dark ? "#E4E5E9" : "#2A2D32"
    readonly property color inkOnInverse: dark ? "#1B1D21" : "#FFFFFF"
    readonly property color inverseAction: dark ? "#2F5BD0" : "#9DB6FF"
    readonly property color muscleMain: "#2F5BD0"      // same blues as the muscle diagrams
    readonly property color muscleHelper: "#8FAAF0"

    // ---- spacing and size (dp) ----
    readonly property int xs: 4
    readonly property int s: 8
    readonly property int m: 12
    readonly property int l: 16
    readonly property int xl: 24
    readonly property int xxl: 32
    readonly property int tap: 48
    readonly property int tapPrimary: 56
    readonly property int radius: 12
    readonly property int wideAt: 840        // rail instead of bottom tabs

    // ---- motion (ms); all 0 when Reduce motion is on ----
    readonly property bool reduceMotion: Prefs.reduceMotion
    readonly property int durPress: reduceMotion ? 0 : 100
    readonly property int durValue: reduceMotion ? 0 : 200
    readonly property int durScreen: reduceMotion ? 0 : 250

    // Mix a colour into the surface: tint(primary, 0.1) = a 10 % wash.
    function tint(c, amount) { return Qt.tint(surface, Qt.rgba(c.r, c.g, c.b, amount)) }
}
