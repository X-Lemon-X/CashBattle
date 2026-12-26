import QtQuick

Rectangle {
    property alias text: badgeText.text
    property color ink: Theme.text
    implicitWidth: Math.max(34, badgeText.implicitWidth + 16)
    implicitHeight: 34
    radius: 7
    color: "transparent"
    border.color: ink
    border.width: 2
    Text {
        id: badgeText
        anchors.centerIn: parent
        color: parent.ink
        font.pixelSize: 16
        font.weight: Font.ExtraBold
    }
}
