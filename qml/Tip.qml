import QtQuick
import QtQuick.Controls.Basic

ToolTip {
    id: tip
    property int maxWidth: 380
    // Centred by the real width: the default uses the width of the text without wrapping.
    x: parent ? (parent.width - width) / 2 : 0
    delay: 700
    padding: 12
    width: Math.min(maxWidth, measure.implicitWidth + 2 * padding + 2)
    TextMetrics {
        id: measure
        readonly property real implicitWidth: advanceWidth + 2
        text: tip.text
        font: content.font
    }
    contentItem: Text {
        id: content
        text: tip.text
        color: Theme.text
        font.pixelSize: 15
        wrapMode: Text.WordWrap
        textFormat: Text.PlainText
    }
    background: Rectangle {
        color: "#2a3350"
        radius: 8
        border.color: Theme.gold
    }
}
