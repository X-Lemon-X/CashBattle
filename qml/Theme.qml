pragma Singleton
import QtQuick

QtObject {
    readonly property color background: "#0a0d16"
    readonly property color panel: "#131826"
    readonly property color raised: "#1d2438"
    readonly property color hover: "#283150"
    readonly property color line: "#2c3651"
    readonly property color text: "#f1f4fb"
    readonly property color muted: "#a3aec8"
    readonly property color gold: "#f7c948"
    readonly property color good: "#23c268"
    readonly property color bad: "#f0525a"
    readonly property color blue: "#5b94ff"
    readonly property color onBright: "#10131c" // text on gold or green

    readonly property string digits: "DSEG7 Classic"
    readonly property int radius: 12
    readonly property int gap: 14

    readonly property var teamColors: ["#2f7bff", "#1fbf6b", "#f5b921", "#e5484d", "#a855f7",
        "#14b8c4", "#ff7a1a", "#ec4899", "#8a94a8"]
}
