import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts

FocusScope {
    id: page

    readonly property var t: setup.texts
    signal helpRequested
    signal fullScreenRequested

    FileDialog {
        id: fileDialog
        currentFolder: setup.questionFolder
        nameFilters: [page.t["setup.fileFilter"] + " (*.txt *.que)"]
        onAccepted: setup.openFile(selectedFile)
    }
    MouseArea { // click beside a field: finish editing it
        anchors.fill: parent
        onClicked: page.forceActiveFocus()
    }

    component NumberRow: RowLayout {
        id: numberRow
        property alias text: caption.text
        property alias value: stepper.value
        property alias to: stepper.to
        property alias from: stepper.from
        property alias step: stepper.step
        signal edited(int newValue)
        Layout.fillWidth: true
        BodyText {
            id: caption
            Layout.fillWidth: true
            Layout.fillHeight: true
            verticalAlignment: Text.AlignVCenter
        }
        Stepper { id: stepper; onEdited: value => numberRow.edited(value) }
    }

    ColumnLayout {
        anchors { fill: parent; margins: 20 }
        spacing: Theme.gap

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.gap
            Column {
                Layout.fillWidth: true
                Text {
                    text: "CASH BATTLE"
                    color: Theme.gold
                    font.pixelSize: 38
                    font.weight: Font.ExtraBold
                }
                BodyText { text: page.t["app.subtitle"]; color: Theme.muted }
            }
            Repeater {
                model: ["pl", "en"]
                TextButton {
                    required property string modelData
                    text: modelData.toUpperCase()
                    primary: setup.language === modelData
                    onClicked: setup.language = modelData
                }
            }
            TextButton {
                text: page.t["judge.fullscreen"] + "  F11"
                help: page.t["judge.fullscreenHelp"]
                onClicked: page.fullScreenRequested()
            }
            TextButton {
                text: page.t["judge.help"] + "  F1"
                onClicked: page.helpRequested()
            }
        }

        // How to start
        Panel {
            Layout.fillWidth: true
            Layout.preferredHeight: intro.implicitHeight + 28
            RowLayout {
                id: intro
                anchors { left: parent.left; right: parent.right; margins: 16 }
                anchors.verticalCenter: parent.verticalCenter
                spacing: 22
                Repeater {
                    model: 4
                    RowLayout {
                        required property int index
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        Layout.alignment: Qt.AlignTop
                        spacing: 12
                        Rectangle {
                            Layout.preferredWidth: 32
                            Layout.preferredHeight: 32
                            Layout.alignment: Qt.AlignTop
                            radius: 16
                            color: Theme.gold
                            Text {
                                anchors.centerIn: parent
                                text: parent.parent.index + 1
                                color: Theme.onBright
                                font.pixelSize: 17
                                font.weight: Font.ExtraBold
                            }
                        }
                        BodyText {
                            Layout.fillWidth: true
                            text: page.t["intro." + (parent.index + 1)]
                            font.pixelSize: 15
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Theme.gap

            // Questions
            Panel {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                ColumnLayout {
                    anchors { fill: parent; margins: 18 }
                    spacing: 10
                    RowLayout {
                        Layout.fillWidth: true
                        Heading {
                            Layout.fillWidth: true
                            text: page.t["setup.questions"]
                        }
                        TextButton {
                            text: page.t["setup.reload"]
                            help: page.t["setup.reloadHelp"]
                            onClicked: setup.reload()
                        }
                        TextButton {
                            text: page.t["setup.choose"]
                            primary: true
                            onClicked: fileDialog.open()
                        }
                    }
                    BodyText {
                        Layout.fillWidth: true
                        text: setup.questionFile || page.t["setup.noFile"]
                        color: Theme.muted
                        wrapMode: Text.NoWrap
                        elide: Text.ElideLeft
                    }
                    BodyText {
                        Layout.fillWidth: true
                        visible: text !== ""
                        text: setup.notice
                        color: Theme.gold
                        wrapMode: Text.Wrap
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        BodyText {
                            Layout.fillWidth: true
                            text: page.t["setup.counts"].arg(setup.availableCount)
                                                        .arg(setup.usedCount)
                            font.weight: Font.DemiBold
                        }
                        TextButton {
                            visible: setup.usedCount > 0
                            text: page.t["setup.resetUsed"]
                            help: page.t["setup.resetUsedHelp"]
                            onClicked: setup.resetUsed()
                        }
                    }
                    BodyText {
                        Layout.fillWidth: true
                        visible: setup.questionFile !== ""
                        text: setup.problems.length > 0
                              ? page.t["setup.problems"].arg(setup.problems.length)
                              : "✓ " + page.t["setup.noProblems"]
                        color: setup.problems.length > 0 ? Theme.bad : Theme.good
                        font.weight: Font.DemiBold
                    }
                    ListView {
                        Layout.fillWidth: true
                        Layout.preferredHeight: Math.min(contentHeight, 130)
                        visible: count > 0
                        clip: true
                        spacing: 6
                        model: setup.problems
                        delegate: BodyText {
                            required property string modelData
                            width: ListView.view.width
                            text: modelData
                            color: "#ffb4b7"
                            font.pixelSize: 14
                        }
                    }
                    BodyText {
                        Layout.topMargin: 6
                        text: page.t["setup.categories"]
                        font.weight: Font.DemiBold
                    }
                    BodyText {
                        text: page.t["setup.categoriesAbout"]
                        color: Theme.muted
                        font.pixelSize: 14
                    }
                    Flickable {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        contentHeight: chips.height
                        clip: true
                        ScrollBar.vertical: ScrollBar {
                        policy: size < 1 ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
                    }
                        Flow {
                            id: chips
                            width: parent.width
                            spacing: 8
                            Repeater {
                                model: setup.categories
                                TextButton {
                                    required property var modelData
                                    implicitHeight: 36
                                    text: modelData.name + "  " + modelData.count
                                    border.color: modelData.enabled ? Theme.good : Theme.line
                                    ink: modelData.enabled ? Theme.text : Theme.muted
                                    opacity: modelData.enabled ? 1 : 0.55
                                    onClicked: setup.setCategoryEnabled(modelData.name,
                                                                        !modelData.enabled)
                                }
                            }
                        }
                    }
                    Toggle {
                        Layout.fillWidth: true
                        text: page.t["setup.music"]
                        checked: setup.includeMusic
                        onToggled: value => setup.includeMusic = value
                    }
                    Toggle {
                        Layout.fillWidth: true
                        text: page.t["setup.fixedOrder"]
                        checked: setup.fixedOrder
                        onToggled: value => setup.fixedOrder = value
                    }
                    Toggle {
                        Layout.fillWidth: true
                        text: page.t["setup.optionsWithQuestion"]
                        checked: setup.optionsWithQuestion
                        onToggled: value => setup.optionsWithQuestion = value
                    }
                    Toggle {
                        Layout.fillWidth: true
                        text: page.t["setup.showNumbers"]
                        checked: setup.showNumbers
                        onToggled: value => setup.showNumbers = value
                    }
                }
            }

            // Teams and rules
            Panel {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                Flickable {
                    anchors { fill: parent; margins: 18 }
                    contentHeight: options.implicitHeight
                    clip: true
                    ScrollBar.vertical: ScrollBar {
                        policy: size < 1 ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
                    }
                    ColumnLayout {
                        id: options
                        width: parent.width - 12 // room for the scroll bar
                        spacing: 9
                        RowLayout {
                            Layout.fillWidth: true
                            Heading {
                                Layout.fillWidth: true
                                text: page.t["setup.teams"]
                            }
                            BodyText { text: page.t["setup.teamCount"]; color: Theme.muted }
                            Stepper {
                                value: setup.teamCount
                                from: 2
                                to: setup.maxTeams
                                onEdited: value => setup.teamCount = value
                            }
                        }
                        Repeater {
                            model: setup.teamCount
                            RowLayout {
                                id: teamRow
                                required property int index
                                readonly property var team: setup.teams[index]
                                Layout.fillWidth: true
                                spacing: 10
                                Rectangle {
                                    Layout.preferredWidth: 42
                                    Layout.preferredHeight: 42
                                    radius: 9
                                    color: teamRow.team.color
                                    border.color: swatch.containsMouse ? "white" : Theme.line
                                    border.width: 2
                                    MouseArea {
                                        id: swatch
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: {
                                            const all = Theme.teamColors;
                                            const next = all.indexOf(teamRow.team.color) + 1;
                                            setup.setTeam(teamRow.index, "color",
                                                          all[next % all.length]);
                                        }
                                    }
                                    Tip {
                                        text: page.t["setup.colorHelp"]
                                        visible: swatch.containsMouse
                                    }
                                }
                                Field {
                                    Layout.fillWidth: true
                                    text: teamRow.team.name
                                    maximumLength: 24
                                    onEditingFinished: {
                                        setup.setTeam(teamRow.index, "name", text);
                                        text = Qt.binding(() => teamRow.team.name);
                                    }
                                }
                                Stepper {
                                    value: teamRow.team.money
                                    from: 300
                                    to: 1000000
                                    step: 100
                                    fieldWidth: 92
                                    onEdited: value => setup.setTeam(teamRow.index, "money", value)
                                }
                            }
                        }
                        Heading {
                            Layout.topMargin: 8
                            text: page.t["setup.rules"]
                        }
                        NumberRow {
                            text: page.t["setup.answerSeconds"]
                            value: setup.answerSeconds
                            from: 5; to: 600; step: 5
                            onEdited: value => setup.answerSeconds = value
                        }
                        NumberRow {
                            text: page.t["setup.hintChance"]
                            value: setup.hintChance
                            step: 5
                            onEdited: value => setup.hintChance = value
                        }
                        NumberRow {
                            text: page.t["setup.blackBoxCount"]
                            value: setup.blackBoxCount
                            to: 20
                            onEdited: value => setup.blackBoxCount = value
                        }
                        NumberRow {
                            text: page.t["setup.blackBoxChance"]
                            value: setup.blackBoxChance
                            step: 5
                            onEdited: value => setup.blackBoxChance = value
                        }
                        Toggle {
                            Layout.fillWidth: true
                            text: page.t["setup.mirrored"]
                            checked: setup.mirrored
                            onToggled: value => setup.mirrored = value
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 20
            BodyText {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignRight
                text: setup.availableCount > 0
                      ? page.t["setup.startAbout"].arg(setup.availableCount)
                      : page.t["setup.noQuestions"]
                color: setup.availableCount > 0 ? Theme.muted : Theme.bad
            }
            TextButton {
                implicitHeight: 58
                implicitWidth: 300
                text: page.t["setup.start"] + "  ▶"
                primary: true
                enabled: setup.availableCount > 0
                onClicked: {
                    page.forceActiveFocus(); // finish editing a field first
                    game.start();
                }
            }
        }
    }
}
