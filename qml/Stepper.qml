import QtQuick
import QtQuick.Layouts

// A number with - and + buttons. The owner keeps the value and changes it in onEdited.
RowLayout {
    id: stepper
    property int value
    property int from: 0
    property int to: 100
    property int step: 1
    property int fieldWidth: 64
    signal edited(int newValue)

    function commit(number) {
        const rounded = Math.round(number / step) * step;
        edited(Math.max(from, Math.min(to, rounded)));
    }

    spacing: 6
    TextButton {
        text: "−"
        implicitWidth: 40
        enabled: stepper.value > stepper.from
        onClicked: stepper.commit(stepper.value - stepper.step)
    }
    Field {
        Layout.preferredWidth: stepper.fieldWidth
        horizontalAlignment: Text.AlignHCenter
        leftPadding: 4
        rightPadding: 4
        text: stepper.value
        inputMethodHints: Qt.ImhDigitsOnly
        validator: IntValidator { bottom: 0; top: 9999999 }
        onEditingFinished: {
            stepper.commit(Number(text));
            text = Qt.binding(() => stepper.value);
        }
    }
    TextButton {
        text: "+"
        implicitWidth: 40
        enabled: stepper.value < stepper.to
        onClicked: stepper.commit(stepper.value + stepper.step)
    }
}
