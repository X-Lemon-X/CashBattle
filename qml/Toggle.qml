import QtQuick

Item {
    id: toggle
    property bool checked
    property alias text: caption.text
    signal toggled(bool value)

    implicitHeight: Math.max(34, caption.implicitHeight)
    implicitWidth: 300
    Rectangle {
        id: track
        width: 46
        height: 26
        radius: 13
        anchors.verticalCenter: parent.verticalCenter
        color: toggle.checked ? Theme.good : Theme.raised
        border.color: Theme.line
        Rectangle {
            width: 20
            height: 20
            radius: 10
            y: 3
            x: toggle.checked ? 23 : 3
            color: Theme.text
            Behavior on x { NumberAnimation { duration: 120 } }
        }
    }
    BodyText {
        id: caption
        anchors { left: track.right; leftMargin: 12; right: parent.right }
        anchors.verticalCenter: parent.verticalCenter
    }
    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: toggle.toggled(!toggle.checked)
    }
}
