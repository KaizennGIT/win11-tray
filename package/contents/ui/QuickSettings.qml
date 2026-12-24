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
    property bool showOutputs: false

    readonly property string volumeIcon: !volume.available || volume.muted || volume.percent === 0 ? "audio-volume-muted"
        : volume.percent < 34 ? "audio-volume-low"
        : volume.percent < 67 ? "audio-volume-medium" : "audio-volume-high"

    icon.name: volumeIcon
    onPressed: wasOpen = panel.visible
    onClicked: panel.visible = !wasOpen

    Volume {
        id: volume
    }

    NightLight {
        id: night
    }

    PlasmaCore.Dialog {
        id: panel
        visualParent: button
        location: Plasmoid.location
        type: PlasmaCore.Dialog.PopupMenu
        hideOnWindowDeactivate: true
        onVisibleChanged: if (!visible) button.showOutputs = false

        mainItem: Item {
            // The Dialog writes to width/height itself, so never bind the limits to them:
            // they would lock at the tallest size and the panel could not shrink.
            readonly property int wantedHeight: content.implicitHeight + 24
            width: 360
            height: wantedHeight
            Layout.minimumWidth: 360
            Layout.maximumWidth: 360
            Layout.minimumHeight: wantedHeight
            Layout.maximumHeight: wantedHeight

            ColumnLayout {
                id: content
                x: 12
                y: 12
                width: parent.width - 24

                GridLayout {
                    columns: 3

                    ColumnLayout {
                        id: nightTile
                        readonly property bool lit: night.state === "on" || night.state === "waiting"
                        readonly property string status: ({ unavailable: "Not set up", on: "On",
                            waiting: "On at night", suspended: "Suspended",
                            elsewhere: "Suspended elsewhere" })[night.state]
                        Layout.preferredWidth: 108
                        Layout.maximumWidth: 108

                        PlasmaComponents.Button {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 48
                            icon.name: nightTile.lit ? "redshift-status-on" : "redshift-status-off"
                            checked: nightTile.lit
                            enabled: nightTile.lit || night.state === "suspended"
                            onClicked: night.toggle()
                            Accessible.name: "Night Light: " + nightTile.status
                        }
                        PlasmaComponents.Label {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            text: "Night Light"
                        }
                        PlasmaComponents.Label {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            elide: Text.ElideRight
                            opacity: 0.7
                            text: nightTile.status
                        }
                    }
                }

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
                    PlasmaComponents.ToolButton {
                        icon.name: button.showOutputs ? "arrow-up" : "arrow-down"
                        onClicked: button.showOutputs = !button.showOutputs
                        Accessible.name: "Choose output device"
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

                Repeater {
                    model: button.showOutputs ? volume.outputs : []
                    delegate: PlasmaComponents.ItemDelegate {
                        required property var modelData
                        Layout.fillWidth: true
                        text: modelData.label
                        icon.name: modelData.current ? "checkmark" : "audio-card"
                        highlighted: modelData.current
                        onClicked: volume.setOutput(modelData.name)
                    }
                }
            }
        }
    }
}
