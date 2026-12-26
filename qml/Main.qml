import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Window

// Two independent windows. A window declared inside the other one would always stay on top of it.
QtObject {
    property Window judgeWindow: ApplicationWindow {
        id: judge

        readonly property var t: setup.texts

        // Fills the second display when there is one, otherwise the display the window is on.
        function togglePlayersFullScreen() {
            if (players.visible && players.visibility === Window.FullScreen) {
                players.showNormal();
                return;
            }
            const other = Array.from(Qt.application.screens).find(s => s.name !== judge.screen.name);
            if (other) {
                players.screen = other;
                players.x = other.virtualX;
                players.y = other.virtualY;
            }
            players.showFullScreen();
        }

        function handleKey(event) {
            const repeatable = event.key === Qt.Key_Up || event.key === Qt.Key_Down;
            if (!game.running || help.visible || confirmEnd.visible || (event.isAutoRepeat && !repeatable))
                return;
            event.accepted = game.pressKey(event.key);
        }

        title: t["window.judge"]
        width: 1360
        height: 860
        minimumWidth: 1180
        minimumHeight: 760
        visible: true
        color: Theme.background
        onClosing: Qt.quit()

        Shortcut {
            sequence: "F1"
            context: Qt.ApplicationShortcut
            onActivated: help.visible = !help.visible
        }
        Shortcut {
            sequence: "F11"
            context: Qt.ApplicationShortcut
            onActivated: judge.togglePlayersFullScreen()
        }
        Shortcut {
            sequence: "Escape"
            enabled: help.visible || confirmEnd.visible
            onActivated: help.visible = confirmEnd.visible = false
        }

        SetupPage {
            anchors.fill: parent
            visible: !game.running
            onHelpRequested: help.visible = true
            onFullScreenRequested: judge.togglePlayersFullScreen()
        }
        JudgePage {
            id: judgePage
            anchors.fill: parent
            visible: game.running
            playersFullScreen: players.visibility === Window.FullScreen
            onVisibleChanged: if (visible) forceActiveFocus()
            onHelpRequested: help.visible = true
            onFullScreenRequested: judge.togglePlayersFullScreen()
            onEndRequested: confirmEnd.visible = true
            Keys.onPressed: event => judge.handleKey(event)
        }
        HelpOverlay {
            id: help
            anchors.fill: parent
            visible: false
        }
        Rectangle {
            id: confirmEnd
            anchors.fill: parent
            visible: false
            color: "#c0000000"
            MouseArea { anchors.fill: parent; hoverEnabled: true }
            Panel {
                anchors.centerIn: parent
                width: 520
                height: 200
                Heading {
                    anchors { left: parent.left; right: parent.right; top: parent.top; margins: 28 }
                    text: judge.t["judge.endQuestion"]
                }
                Row {
                    anchors { right: parent.right; bottom: parent.bottom; margins: 24 }
                    spacing: Theme.gap
                    TextButton {
                        text: judge.t["common.no"]
                        onClicked: confirmEnd.visible = false
                    }
                    TextButton {
                        text: judge.t["common.yes"]
                        primary: true
                        onClicked: {
                            confirmEnd.visible = false;
                            game.stop();
                        }
                    }
                }
            }
        }
    }

    property Window playersWindow: Window {
        id: players
        title: judge.t["window.players"]
        width: 1120
        height: 630
        visible: true
        color: "black"

        PlayersView {
            anchors.fill: parent
            info: game.publicView
            seconds: game.secondsLeft
            totalSeconds: setup.answerSeconds
            clockRunning: game.clockRunning
            spinning: game.spinning
            spinText: game.spinText
            mirrored: setup.mirrored
            // The judge can keep using the keys after clicking on this window.
            focus: true
            Keys.onPressed: event => judge.handleKey(event)
        }
    }
}
