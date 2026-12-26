import QtQuick
import QtQuick.Layouts

// A team on the judge screen. The whole card is the team's button.
Rectangle {
    id: card

    required property var team // from GameController.publicView
    required property var info // from GameController.actions
    readonly property color tone: team.color || "gray"
    readonly property bool possible: info.enabled === true
    signal clicked

    implicitHeight: 150
    radius: Theme.radius
    color: team.active ? Qt.darker(tone, 2.2)
                       : area.containsMouse && possible ? Theme.hover : Theme.panel
    border.color: possible || team.active ? tone : Theme.line
    border.width: team.active ? 4 : 2
    opacity: team.out ? 0.45 : 1

    ColumnLayout {
        anchors { fill: parent; margins: 13 }
        spacing: 4
        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            KeyBadge {
                text: card.info.key || ""
                opacity: card.possible ? 1 : 0.35
            }
            BodyText {
                Layout.fillWidth: true
                text: card.team.name || ""
                font.pixelSize: 19
                font.weight: Font.ExtraBold
                wrapMode: Text.NoWrap
                elide: Text.ElideRight
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Text {
                Layout.fillWidth: true
                text: card.team.money || 0
                color: Theme.text
                font.family: Theme.digits
                font.pixelSize: 25
            }
            Text {
                visible: card.team.bid > 0
                text: card.team.bid || 0
                color: Theme.gold
                font.family: Theme.digits
                font.pixelSize: 21
            }
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 34
            radius: 8
            color: card.possible ? card.tone : "transparent"
            BodyText {
                anchors { fill: parent; leftMargin: 4; rightMargin: 4 }
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                text: card.info.label || ""
                // Dark or white text, whichever reads better on the team color.
                color: !card.possible ? Theme.muted
                       : 0.3 * card.tone.r + 0.59 * card.tone.g + 0.11 * card.tone.b > 0.5
                         ? Theme.onBright : "white"
                font.pixelSize: 16
                font.weight: Font.ExtraBold
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 11
                wrapMode: Text.NoWrap
            }
        }
    }
    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: card.possible ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: card.clicked()
    }
    Tip {
        y: card.height + 6 // below, the line above tells the judge what to do
        text: card.info.help || ""
        visible: area.containsMouse && !area.pressed && text !== ""
    }
}
