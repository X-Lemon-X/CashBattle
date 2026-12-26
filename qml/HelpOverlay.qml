import QtQuick
import QtQuick.Layouts

Rectangle {
    id: overlay

    readonly property var t: setup.texts
    readonly property var keys: [
        ["Enter", "help.action.next"], ["Z X C V B", "help.action.team"],
        ["↑", "help.action.increase"], ["↓", "help.action.decrease"],
        ["A", "help.action.correct"], ["D", "help.action.wrong"],
        ["H", "help.action.useHint"], ["S", "help.action.clock"],
        ["E", "help.action.extraPool"], ["P", "help.action.penalty"],
        ["U", "help.action.undo"], ["F11", "judge.fullscreenHelp"]
    ]

    color: "#d8000000"
    MouseArea { anchors.fill: parent; hoverEnabled: true; onWheel: {} }

    Panel {
        anchors { fill: parent; margins: 28 }
        ColumnLayout {
            anchors { fill: parent; margins: 24 }
            spacing: 14
            RowLayout {
                Layout.fillWidth: true
                Heading {
                    Layout.fillWidth: true
                    text: overlay.t["help.title"]
                    font.pixelSize: 28
                }
                TextButton {
                    text: overlay.t["common.close"] + "  Esc"
                    primary: true
                    onClicked: overlay.visible = false
                }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 32
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 45
                    Layout.alignment: Qt.AlignTop
                    spacing: 9
                    Heading { text: overlay.t["help.round"]; color: Theme.gold }
                    Repeater {
                        model: 5
                        BodyText {
                            required property int index
                            Layout.fillWidth: true
                            text: (index + 1) + ".  " + overlay.t["help.round." + (index + 1)]
                        }
                    }
                    Heading {
                        Layout.topMargin: 12
                        text: overlay.t["help.file"]
                        color: Theme.gold
                    }
                    BodyText {
                        Layout.fillWidth: true
                        text: overlay.t["help.file.about"]
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: example.implicitHeight + 24
                        radius: 8
                        color: Theme.background
                        BodyText {
                            id: example
                            x: 14; y: 12
                            text: overlay.t["help.file.example"]
                            font.family: "monospace"
                            font.pixelSize: 15
                        }
                    }
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 55
                    Layout.alignment: Qt.AlignTop
                    spacing: 9
                    Heading { text: overlay.t["help.keys"]; color: Theme.gold }
                    Repeater {
                        model: overlay.keys
                        RowLayout {
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: 14
                            Item {
                                Layout.preferredWidth: 104
                                Layout.preferredHeight: 34
                                KeyBadge { text: parent.parent.modelData[0] }
                            }
                            BodyText {
                                Layout.fillWidth: true
                                text: overlay.t[parent.modelData[1]]
                                font.pixelSize: 14
                            }
                        }
                    }
                }
            }
            Item { Layout.fillHeight: true }
        }
    }
}
