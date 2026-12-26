import QtQuick
import QtQuick.Layouts

FocusScope {
    id: page

    property bool playersFullScreen
    readonly property var t: setup.texts
    readonly property var info: game.judgeView
    readonly property var shared: game.publicView
    readonly property var teams: shared.teams || []
    signal helpRequested
    signal fullScreenRequested
    signal endRequested

    ColumnLayout {
        anchors { fill: parent; margins: 16 }
        spacing: Theme.gap

        // What to do now
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.gap
            Panel {
                Layout.fillWidth: true
                Layout.preferredHeight: 76
                border.color: Theme.gold
                RowLayout {
                    anchors { fill: parent; leftMargin: 16; rightMargin: 16 }
                    spacing: 18
                    Rectangle {
                        Layout.preferredWidth: phaseName.implicitWidth + 28
                        Layout.preferredHeight: 42
                        radius: 21
                        color: Theme.gold
                        Text {
                            id: phaseName
                            anchors.centerIn: parent
                            text: page.info.phaseName || ""
                            color: Theme.onBright
                            font.pixelSize: 18
                            font.weight: Font.ExtraBold
                        }
                    }
                    BodyText {
                        Layout.fillWidth: true
                        text: page.info.todo || ""
                        font.pixelSize: 20
                        font.weight: Font.DemiBold
                        maximumLineCount: 2
                        elide: Text.ElideRight
                    }
                }
            }
            TextButton {
                Layout.preferredHeight: 76
                text: page.t["judge.help"] + "  F1"
                onClicked: page.helpRequested()
            }
            TextButton {
                Layout.preferredHeight: 76
                text: page.t["judge.end"]
                onClicked: page.endRequested()
            }
        }

        BodyText {
            Layout.fillWidth: true
            visible: text !== ""
            text: game.warning
            color: Theme.bad
            font.weight: Font.DemiBold
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Theme.gap

            // Teams and buttons
            ColumnLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 60
                Layout.fillHeight: true
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    Repeater {
                        model: page.teams.length
                        TeamButton {
                            required property int index
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            team: page.teams[index] || ({})
                            info: game.actions["team" + index] || ({})
                            onClicked: game.trigger("team" + index)
                        }
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    ActionButton {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 68
                        Layout.preferredHeight: 84
                        action: "next"
                        accent: Theme.gold
                        filled: true
                    }
                    ActionButton {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 32
                        Layout.preferredHeight: 84
                        action: "undo"
                        accent: Theme.muted
                    }
                }
                GridLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    columns: 2
                    rowSpacing: 10
                    columnSpacing: 10
                    Repeater {
                        model: [
                            { action: "correct", accent: Theme.good },
                            { action: "wrong", accent: Theme.bad },
                            { action: "useHint", accent: Theme.blue },
                            { action: "clock", accent: Theme.blue },
                            { action: "increase", accent: Theme.gold },
                            { action: "decrease", accent: Theme.gold },
                            { action: "extraPool", accent: Theme.gold },
                            { action: "penalty", accent: Theme.bad },
                            { action: "auctionHint", accent: Theme.blue },
                            { action: "auctionBlackBox", accent: Theme.blue }
                        ]
                        ActionButton {
                            required property var modelData
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.preferredWidth: 1
                            Layout.maximumHeight: 110
                            action: modelData.action
                            accent: modelData.accent
                            filled: action === "correct" || action === "wrong"
                        }
                    }
                }
            }

            // Question and preview
            ColumnLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 40
                Layout.fillHeight: true
                spacing: 10

                Panel {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    ColumnLayout {
                        anchors { fill: parent; margins: 16 }
                        spacing: 8
                        RowLayout {
                            Layout.fillWidth: true
                            BodyText {
                                Layout.fillWidth: true
                                opacity: page.info.round > 0 ? 1 : 0
                                text: page.t["judge.round"].arg(page.info.round || 0)
                                                           .arg(page.info.total || 0)
                                color: Theme.muted
                            }
                            BodyText {
                                visible: (page.info.blackBoxesLeft || 0) > 0
                                text: page.t["judge.blackBoxes"].arg(page.info.blackBoxesLeft || 0)
                                color: Theme.muted
                            }
                            BodyText {
                                visible: page.info.music === true
                                text: "♪ " + page.t["judge.music"]
                                color: Theme.gold
                                font.weight: Font.DemiBold
                            }
                        }
                        BodyText {
                            Layout.fillWidth: true
                            visible: text !== ""
                            text: page.info.category || ""
                            color: Theme.gold
                            font.pixelSize: 24
                            font.weight: Font.ExtraBold
                            fontSizeMode: Text.HorizontalFit
                            minimumPixelSize: 14
                            wrapMode: Text.NoWrap
                            elide: Text.ElideRight
                        }
                        BodyText {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            verticalAlignment: Text.AlignVCenter
                            text: page.info.question
                                  || (page.info.category ? "" : page.t["judge.noQuestion"])
                            color: page.info.question ? Theme.text : Theme.muted
                            font.pixelSize: 22
                            font.weight: page.info.question ? Font.DemiBold : Font.Normal
                            Layout.minimumHeight: 60
                            fontSizeMode: Text.Fit
                            minimumPixelSize: 11
                            elide: Text.ElideRight
                        }
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: answer.implicitHeight + 20
                            visible: !!page.info.correct
                            radius: 9
                            color: Theme.good
                            BodyText {
                                id: answer
                                anchors { left: parent.left; right: parent.right; margins: 14 }
                                anchors.verticalCenter: parent.verticalCenter
                                text: "✓  " + (page.info.correct || "")
                                color: Theme.onBright
                                font.pixelSize: text.length > 80 ? 15 : 21
                                font.weight: Font.ExtraBold
                            }
                        }
                        Repeater {
                            model: page.info.wrong || []
                            BodyText {
                                required property string modelData
                                Layout.fillWidth: true
                                Layout.leftMargin: 14
                                text: "✗  " + modelData
                                color: "#ff9a9f"
                                font.pixelSize: text.length > 80 ? 14 : 17
                            }
                        }
                        BodyText {
                            Layout.fillWidth: true
                            visible: !!page.info.correct
                            text: page.t["judge.hidden"]
                            color: Theme.muted
                            font.pixelSize: 14
                        }
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    BodyText {
                        Layout.fillWidth: true
                        text: page.t["judge.preview"]
                        color: Theme.muted
                    }
                    TextButton {
                        implicitHeight: 34
                        text: page.playersFullScreen ? page.t["judge.fullscreenOff"] + "  F11"
                                                     : page.t["judge.fullscreen"] + "  F11"
                        help: page.t["judge.fullscreenHelp"]
                        onClicked: page.fullScreenRequested()
                    }
                }
                PlayersView {
                    Layout.fillWidth: true
                    Layout.preferredHeight: width * 9 / 16
                    info: page.shared
                    seconds: game.secondsLeft
                    totalSeconds: setup.answerSeconds
                    clockRunning: game.clockRunning
                    spinning: game.spinning
                    spinText: game.spinText
                    mirrored: setup.mirrored
                    border.color: Theme.line
                }
            }
        }
    }
}
