import QtQuick
import QtQuick.Layouts
import org.kde.plasma.components as PlasmaComponents
import io.github.kaizenngit.tray

// Device name, mute button, slider and device picker for one Volume (output or mic).
ColumnLayout {
    id: row
    required property Volume volume
    required property string muteIcon
    required property string noDevice
    required property string pickerName
    property bool expanded: false
    signal expandClicked()

    PlasmaComponents.Label {
        Layout.fillWidth: true
        text: row.volume.available ? row.volume.device : row.noDevice
        textFormat: Text.PlainText
        elide: Text.ElideRight
    }

    RowLayout {
        enabled: row.volume.available

        PlasmaComponents.ToolButton {
            icon.name: row.muteIcon
            onClicked: row.volume.muted = !row.volume.muted
            Accessible.name: row.volume.muted ? "Unmute" : "Mute"
        }
        PlasmaComponents.Slider {
            id: slider
            Layout.fillWidth: true
            from: 0
            to: 100
            stepSize: 1
            onMoved: row.volume.percent = Math.round(value) // user input only
            MouseArea { // same scroll step as the panel icon
                anchors.fill: parent
                acceptedButtons: Qt.NoButton
                onWheel: event => row.volume.wheel(event.angleDelta.y)
            }
        }
        PlasmaComponents.Label {
            Layout.minimumWidth: 40
            horizontalAlignment: Text.AlignRight
            text: row.volume.percent + "%"
        }
        PlasmaComponents.ToolButton {
            icon.name: row.expanded ? "arrow-up" : "arrow-down"
            onClicked: row.expandClicked()
            Accessible.name: row.pickerName
        }

        // Follow outside changes, but never fight the user's finger.
        Binding {
            target: slider
            property: "value"
            value: row.volume.percent
            when: !slider.pressed
            restoreMode: Binding.RestoreNone
        }
    }

    Repeater {
        model: row.expanded ? row.volume.devices : []
        delegate: PlasmaComponents.ItemDelegate {
            required property var modelData
            Layout.fillWidth: true
            text: modelData.label
            icon.name: modelData.current ? "checkmark" : "audio-card"
            highlighted: modelData.current
            onClicked: row.volume.setDevice(modelData.name)
        }
    }
}
