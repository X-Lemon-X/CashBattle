import QtQuick
import QtQuick.Controls.Basic

TextField {
    id: field
    color: Theme.text
    font.pixelSize: 17
    leftPadding: 12
    implicitHeight: 42
    selectByMouse: true
    background: Rectangle {
        radius: 8
        color: Theme.background
        border.color: field.activeFocus ? Theme.gold : Theme.line
    }
}
