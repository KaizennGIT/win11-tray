import QtQuick
import QtQuick.Layouts
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.components as PlasmaComponents
import io.github.kaizenngit.tray

// The panel button and the floating Quick Settings panel it opens.
PlasmaComponents.ToolButton {
    id: button
    property bool wasOpen: false

    readonly property string volumeIcon: !volume.available || volume.muted || volume.percent === 0 ? "audio-volume-muted"
        : volume.percent < 34 ? "audio-volume-low"
        : volume.percent < 67 ? "audio-volume-medium" : "audio-volume-high"

    icon.name: volumeIcon
    onPressed: wasOpen = panel.visible
    onClicked: panel.visible = !wasOpen

    Volume {
        id: volume
    }

    PlasmaCore.Dialog {
        id: panel
        visualParent: button
        location: Plasmoid.location
        type: PlasmaCore.Dialog.PopupMenu
        hideOnWindowDeactivate: true

        mainItem: Item {
            width: 360
            height: content.implicitHeight + 24
            Layout.minimumWidth: width
            Layout.maximumWidth: width
            Layout.minimumHeight: height
            Layout.maximumHeight: height

            ColumnLayout {
                id: content
                x: 12
                y: 12
                width: parent.width - 24

                PlasmaComponents.Label {
                    Layout.fillWidth: true
                    text: volume.available ? volume.device : "No output device"
                    elide: Text.ElideRight
                }

                RowLayout {
                    enabled: volume.available

                    PlasmaComponents.ToolButton {
                        icon.name: button.volumeIcon
                        onClicked: volume.muted = !volume.muted
                    }
                    PlasmaComponents.Slider {
                        id: slider
                        Layout.fillWidth: true
                        from: 0
                        to: 100
                        stepSize: 1
                        onMoved: volume.percent = Math.round(value) // user input only
                    }
                    PlasmaComponents.Label {
                        Layout.minimumWidth: 40
                        horizontalAlignment: Text.AlignRight
                        text: volume.percent + "%"
                    }

                    // Follow outside changes, but never fight the user's finger.
                    Binding {
                        target: slider
                        property: "value"
                        value: volume.percent
                        when: !slider.pressed
                        restoreMode: Binding.RestoreNone
                    }
                }
            }
        }
    }
}
