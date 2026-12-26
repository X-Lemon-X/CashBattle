import QtQuick
import QtQuick.Layouts
import QtQuick.Shapes

// The big screen. It knows only what is passed in, so it cannot show the correct answer.
Rectangle {
    id: view

    required property var info // GameController.publicView
    required property int seconds
    required property int totalSeconds
    required property bool clockRunning
    required property bool spinning
    required property string spinText
    required property bool mirrored
    readonly property var t: setup.texts

    // All sizes scale with it. Never zero: the size is unknown until the first layout.
    readonly property real u: Math.max(0.1, Math.min(width / 1600, height / 900))
    readonly property string phase: info.phase || ""
    readonly property var teams: info.teams || []
    readonly property bool answering: phase === "answering"
    readonly property bool started: phase !== ""

    color: "#05070d"
    clip: true

    component Money: Text {
        property real amount: 0
        property real shown: amount
        Behavior on shown { NumberAnimation { duration: 450; easing.type: Easing.OutCubic } }
        text: Math.round(shown)
        font.family: Theme.digits
        color: Theme.text
    }
    component Caption: Text {
        color: Theme.muted
        font.pixelSize: 22 * view.u
        font.weight: Font.DemiBold
        font.letterSpacing: 3 * view.u
    }

    // Soft spotlight behind everything.
    Shape {
        anchors.fill: parent
        ShapePath {
            strokeWidth: -1
            fillGradient: RadialGradient {
                centerX: view.width / 2; centerY: view.height * 0.38
                focalX: centerX; focalY: centerY
                centerRadius: view.width * 0.62
                GradientStop { position: 0; color: "#1b2650" }
                GradientStop { position: 0.55; color: "#0c1126" }
                GradientStop { position: 1; color: "#05070d" }
            }
            startX: 0; startY: 0
            PathLine { x: view.width; y: 0 }
            PathLine { x: view.width; y: view.height }
            PathLine { x: 0; y: view.height }
        }
    }

    ColumnLayout {
        anchors { fill: parent; margins: 36 * view.u }
        spacing: 26 * view.u

        // Headline, pool, clock
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 170 * view.u
            visible: view.started

            Column {
                anchors { left: parent.left; verticalCenter: parent.verticalCenter }
                width: parent.width * 0.3
                spacing: 6 * view.u
                Text {
                    width: parent.width
                    text: view.info.headline || ""
                    color: Theme.text
                    font.pixelSize: 46 * view.u
                    font.weight: Font.ExtraBold
                    wrapMode: Text.WordWrap
                }
                Caption {
                    visible: (view.info.number || 0) > 0
                    text: view.t["public.question"].arg(view.info.number || 0)
                }
            }
            Column {
                anchors.centerIn: parent
                spacing: 12 * view.u
                Caption {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: view.t["public.pool"]
                    color: Theme.gold
                }
                Money {
                    anchors.horizontalCenter: parent.horizontalCenter
                    amount: view.info.pool || 0
                    color: Theme.gold
                    font.pixelSize: 96 * view.u
                }
            }
            Item {
                id: clock
                readonly property bool late: view.answering && view.seconds <= 10
                readonly property color tone: late ? Theme.bad : view.answering ? Theme.blue
                                                                                : Theme.line
                anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                width: 166 * view.u
                height: width
                opacity: view.answering ? 1 : 0.45
                Shape {
                    anchors.fill: parent
                    layer.enabled: true
                    layer.samples: 4
                    ShapePath {
                        strokeColor: Theme.raised
                        strokeWidth: 12 * view.u
                        fillColor: "transparent"
                        PathAngleArc {
                            centerX: clock.width / 2; centerY: centerX
                            radiusX: centerX - 8 * view.u; radiusY: radiusX
                            startAngle: 0; sweepAngle: 360
                        }
                    }
                    ShapePath {
                        strokeColor: clock.tone
                        strokeWidth: 12 * view.u
                        capStyle: ShapePath.RoundCap
                        fillColor: "transparent"
                        PathAngleArc {
                            centerX: clock.width / 2; centerY: centerX
                            radiusX: centerX - 8 * view.u; radiusY: radiusX
                            startAngle: -90
                            sweepAngle: 360 * view.seconds / Math.max(1, view.totalSeconds)
                            Behavior on sweepAngle { NumberAnimation { duration: 300 } }
                        }
                    }
                }
                Text {
                    anchors.centerIn: parent
                    text: view.seconds
                    color: clock.late ? Theme.bad : Theme.text
                    font.family: Theme.digits
                    font.pixelSize: (view.seconds > 99 ? 40 : 56) * view.u
                }
                Caption {
                    anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom }
                    anchors.bottomMargin: 28 * view.u
                    text: view.t["public.time"]
                    font.pixelSize: 15 * view.u
                }
            }
        }

        // Stage: category, question, results
        Item {
            id: stage
            Layout.fillWidth: true
            Layout.fillHeight: true

            // Title or the result of the last round
            Column {
                anchors.centerIn: parent
                width: parent.width
                spacing: 18 * view.u
                visible: !view.started || view.phase === "idle" || view.phase === "penalty"
                         || view.phase === "finished"
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: view.info.result ? view.info.result
                          : view.phase === "finished" ? view.t["public.end"] : "CASH BATTLE"
                    color: !view.info.result ? Theme.gold
                           : view.info.resultCorrect ? Theme.good : Theme.bad
                    font.pixelSize: (view.info.result ? 58 : 104) * view.u
                    font.weight: Font.ExtraBold
                }
                Caption {
                    anchors.horizontalCenter: parent.horizontalCenter
                    visible: text !== ""
                    text: !view.started ? view.t["public.welcome"]
                          : view.phase === "finished" && view.info.result ? view.t["public.end"]
                                                                          : ""
                    font.pixelSize: 34 * view.u
                }
            }

            // Category on its own
            Rectangle {
                id: board
                anchors.centerIn: parent
                visible: !view.answering && (view.spinning || !!view.info.category)
                width: Math.min(parent.width, 1180 * view.u)
                height: 210 * view.u
                radius: 26 * view.u
                color: "#0d1329"
                border.color: view.spinning ? Theme.blue : Theme.gold
                border.width: 5 * view.u
                Text {
                    anchors { fill: parent; margins: 26 * view.u }
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    text: view.spinning ? view.spinText : view.info.category || ""
                    color: view.spinning ? Theme.text : Theme.gold
                    font.pixelSize: 88 * view.u
                    font.weight: Font.ExtraBold
                    fontSizeMode: Text.Fit
                    minimumPixelSize: 24 * view.u
                    wrapMode: Text.WordWrap
                }
                onVisibleChanged: if (visible) pop.restart()
                Connections {
                    target: view
                    function onSpinningChanged() { if (!view.spinning) pop.restart(); }
                }
                NumberAnimation {
                    id: pop
                    target: board; property: "scale"
                    from: 0.85; to: 1; duration: 380; easing.type: Easing.OutBack
                }
            }
            Row { // sound bars of a music question
                anchors { horizontalCenter: parent.horizontalCenter; top: board.bottom }
                anchors.topMargin: 14 * view.u
                visible: view.phase === "music"
                spacing: 9 * view.u
                Repeater {
                    model: 15
                    Rectangle {
                        id: bar
                        required property int index
                        width: 12 * view.u
                        height: 14 * view.u
                        radius: width / 2
                        color: Theme.gold
                        SequentialAnimation on height {
                            running: view.phase === "music" && view.visible
                            loops: Animation.Infinite
                            NumberAnimation {
                                to: (24 + (bar.index * 37) % 34) * view.u
                                duration: 260 + (bar.index * 53) % 240
                            }
                            NumberAnimation {
                                to: 12 * view.u
                                duration: 260 + (bar.index * 71) % 240
                            }
                        }
                    }
                }
            }

            // Question and, after a hint, four answers
            ColumnLayout {
                anchors.fill: parent
                visible: view.answering
                spacing: 16 * view.u
                Caption {
                    Layout.alignment: Qt.AlignHCenter
                    text: view.seconds === 0 ? view.t["public.timeUp"] : view.info.category || ""
                    color: view.seconds === 0 ? Theme.bad : Theme.gold
                    font.pixelSize: 30 * view.u
                }
                Text {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    text: view.info.question || ""
                    color: Theme.text
                    font.pixelSize: 58 * view.u
                    font.weight: Font.DemiBold
                    fontSizeMode: Text.Fit
                    minimumPixelSize: 18 * view.u
                    wrapMode: Text.WordWrap
                }
                GridLayout {
                    Layout.fillWidth: true
                    visible: (view.info.options || []).length > 0
                    columns: 2
                    rowSpacing: 14 * view.u
                    columnSpacing: 20 * view.u
                    Repeater {
                        model: view.info.options || []
                        Rectangle {
                            required property int index
                            required property string modelData
                            opacity: modelData === "" ? 0.25 : 1 // removed by a hint
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            Layout.preferredHeight: 84 * view.u
                            radius: 18 * view.u
                            color: "#131b38"
                            border.color: Theme.blue
                            border.width: 3 * view.u
                            Text {
                                id: letter
                                anchors { left: parent.left; leftMargin: 26 * view.u }
                                anchors.verticalCenter: parent.verticalCenter
                                text: "ABCD"[parent.index]
                                color: Theme.gold
                                font.pixelSize: 38 * view.u
                                font.weight: Font.ExtraBold
                            }
                            Text {
                                anchors { left: letter.right; right: parent.right }
                                anchors { top: parent.top; bottom: parent.bottom }
                                anchors.leftMargin: 22 * view.u
                                anchors.rightMargin: 18 * view.u
                                verticalAlignment: Text.AlignVCenter
                                text: parent.modelData
                                color: Theme.text
                                font.pixelSize: 34 * view.u
                                font.weight: Font.DemiBold
                                fontSizeMode: Text.Fit
                                minimumPixelSize: 13 * view.u
                                wrapMode: Text.WordWrap
                            }
                        }
                    }
                }
            }
        }

        // Teams
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 270 * view.u
            Layout.maximumHeight: 270 * view.u
            visible: view.started
            spacing: 24 * view.u
            layoutDirection: view.mirrored ? Qt.RightToLeft : Qt.LeftToRight
            Repeater {
                model: view.teams.length // a number, so the cards stay and can animate
                Rectangle {
                    id: card
                    required property int index
                    readonly property var team: view.teams[index] || ({})
                    readonly property color tone: team.color || "gray"
                    readonly property bool winner: view.phase === "finished" && team.place === 1
                    readonly property bool lit: team.active === true || winner

                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    Layout.fillHeight: true
                    radius: 24 * view.u
                    opacity: team.out ? 0.35 : 1
                    border.color: lit ? "white" : tone
                    border.width: (lit ? 6 : 3) * view.u
                    gradient: Gradient {
                        GradientStop {
                            position: 0
                            color: card.lit ? card.tone : Qt.darker(card.tone, 3.2)
                        }
                        GradientStop {
                            position: 1
                            color: Qt.darker(card.tone, card.lit ? 1.9 : 6)
                        }
                    }
                    scale: lit ? 1.03 : 1
                    Behavior on scale { NumberAnimation { duration: 180 } }
                    Behavior on opacity { NumberAnimation { duration: 400 } }

                    Column {
                        anchors.centerIn: parent
                        width: parent.width - 30 * view.u
                        spacing: 11 * view.u
                        Text {
                            width: parent.width
                            horizontalAlignment: Text.AlignHCenter
                            text: (view.phase === "finished" ? card.team.place + ". " : "")
                                  + (card.team.name || "")
                            color: Theme.text
                            font.pixelSize: 34 * view.u
                            font.weight: Font.ExtraBold
                            elide: Text.ElideRight
                        }
                        Money {
                            anchors.horizontalCenter: parent.horizontalCenter
                            amount: card.team.money || 0
                            font.pixelSize: 62 * view.u
                        }
                        Caption {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: view.t["public.account"]
                            color: Theme.text
                            opacity: 0.75
                            font.pixelSize: 16 * view.u
                        }
                        Rectangle {
                            anchors.horizontalCenter: parent.horizontalCenter
                            width: bidRow.width + 36 * view.u
                            height: 58 * view.u
                            radius: height / 2
                            color: "#a0000000"
                            opacity: card.team.bid > 0 ? 1 : 0
                            Row {
                                id: bidRow
                                anchors.centerIn: parent
                                spacing: 14 * view.u
                                Caption {
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: view.t["public.bid"]
                                    color: Theme.gold
                                    font.pixelSize: 16 * view.u
                                }
                                Money {
                                    anchors.verticalCenter: parent.verticalCenter
                                    amount: card.team.bid || 0
                                    color: Theme.gold
                                    font.pixelSize: 32 * view.u
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
