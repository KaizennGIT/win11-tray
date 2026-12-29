import QtQuick
import QtQuick.Layouts
import org.kde.plasma.components as PlasmaComponents
import org.kde.kirigami as Kirigami
import io.github.kaizenngit.tray

// Screen name and brightness slider for one display.
ColumnLayout {
    id: row
    required property Brightness control
    required property var display // {name, label, percent}
    property int scrolled: 0

    PlasmaComponents.Label {
        Layout.fillWidth: true
        text: row.display ? row.display.label : ""
        textFormat: Text.PlainText // monitor names come from the hardware
        elide: Text.ElideRight
    }

    RowLayout {
        Kirigami.Icon {
            implicitWidth: 16
            implicitHeight: 16
            source: "brightness-high"
        }
        PlasmaComponents.Slider {
            id: slider
            Layout.fillWidth: true
            from: 0
            to: 100
            stepSize: 1
            Accessible.name: "Brightness"
            onMoved: row.control.setPercent(row.display.name, Math.round(value))
            MouseArea { // 5% per wheel notch, like volume
                anchors.fill: parent
                acceptedButtons: Qt.NoButton
                onWheel: event => {
                    row.scrolled += event.angleDelta.y
                    const notches = Math.trunc(row.scrolled / 120)
                    row.scrolled -= notches * 120
                    if (notches !== 0)
                        row.control.setPercent(row.display.name, row.display.percent + notches * 5)
                }
            }
        }
        PlasmaComponents.Label {
            Layout.minimumWidth: 40
            horizontalAlignment: Text.AlignRight
            text: (row.display ? row.display.percent : 0) + "%"
        }

        // Follow outside changes, but never fight the user's finger.
        Binding {
            target: slider
            property: "value"
            value: row.display ? row.display.percent : 0
            when: !slider.pressed
            restoreMode: Binding.RestoreNone
        }
    }
}
