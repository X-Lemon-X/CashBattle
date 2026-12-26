import QtQuick
import QtQuick.Layouts

// One judge action: key, what it does now, a short explanation, and a longer one on hover.
Rectangle {
    id: button

    required property string action
    property color accent: Theme.blue
    property bool filled: false // the main button
    readonly property var info: game.actions[action] || ({})
    readonly property bool possible: info.enabled === true
    readonly property bool bright: filled && possible
    readonly property color ink: bright ? Theme.onBright : Theme.text

    implicitHeight: 62
    radius: Theme.radius
    color: bright ? (area.containsMouse ? Qt.lighter(accent, 1.12) : accent)
                  : possible ? (area.containsMouse ? Theme.hover : Theme.raised) : "transparent"
    border.color: possible ? accent : Theme.line
    border.width: possible ? 2 : 1
    scale: area.pressed && possible ? 0.98 : 1

    RowLayout {
        anchors { fill: parent; leftMargin: 14; rightMargin: 14 }
        spacing: 14
        opacity: button.possible ? 1 : 0.5

        KeyBadge {
            text: button.info.key || ""
            ink: button.bright ? Theme.onBright : button.possible ? button.accent : Theme.text
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 1
            BodyText {
                Layout.fillWidth: true
                text: button.info.label || ""
                color: button.ink
                font.pixelSize: button.filled ? 24 : 18
                font.weight: Font.DemiBold
                wrapMode: Text.NoWrap
                elide: Text.ElideRight
            }
            BodyText {
                Layout.fillWidth: true
                text: button.info.description || ""
                color: button.bright ? Theme.onBright : Theme.muted
                font.pixelSize: button.filled ? 16 : 14
                wrapMode: Text.NoWrap
                elide: Text.ElideRight
            }
        }
    }
    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: button.possible ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: game.trigger(button.action)
    }
    Tip {
        text: button.info.help || ""
        visible: area.containsMouse && !area.pressed && text !== ""
    }
}
