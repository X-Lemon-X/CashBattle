import QtQuick

Rectangle {
    id: button
    property alias text: caption.text
    property string help
    property bool primary: false
    property color ink: primary ? Theme.onBright : Theme.text
    signal clicked

    implicitWidth: caption.implicitWidth + 32
    implicitHeight: 42
    radius: 9
    opacity: enabled ? 1 : 0.4
    color: primary ? (area.containsMouse ? Qt.lighter(Theme.gold, 1.15) : Theme.gold)
                   : (area.containsMouse ? Theme.hover : Theme.raised)
    border.color: primary ? "transparent" : Theme.line

    Text {
        id: caption
        anchors.centerIn: parent
        color: button.ink
        font.pixelSize: 16
        font.weight: Font.DemiBold
    }
    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: button.clicked()
    }
    Tip {
        text: button.help
        visible: button.help !== "" && area.containsMouse
    }
}
