import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC
import QtQml.Models
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.components as PlasmaComponents
import io.github.kaizenngit.tray

// The panel button and the floating Quick Settings panel it opens.
PlasmaComponents.ToolButton {
    id: button
    property bool wasOpen: false
    property bool showOutputs: false
    property bool showDevices: false
    property bool showNetworks: false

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

    Bluetooth {
        id: bt
    }

    Wifi {
        id: wifi
        onChanged: button.syncNetworks()
    }

    // Rows are updated in place so the list keeps its scroll position.
    ListModel { id: networkModel }
    function syncNetworks() {
        const list = wifi.networks
        for (let i = 0; i < list.length; i++) {
            if (i < networkModel.count)
                networkModel.set(i, list[i])
            else
                networkModel.append(list[i])
        }
        if (networkModel.count > list.length)
            networkModel.remove(list.length, networkModel.count - list.length)
    }
    Component.onCompleted: syncNetworks()

    Timer {
        interval: 15000
        repeat: true
        triggeredOnStart: true
        running: button.showNetworks && panel.visible
        onTriggered: wifi.scan()
    }

    PlasmaCore.Dialog {
        id: panel
        visualParent: button
        location: Plasmoid.location
        type: PlasmaCore.Dialog.PopupMenu
        hideOnWindowDeactivate: true
        onVisibleChanged: if (!visible) {
            button.showOutputs = false
            button.showDevices = false
            button.showNetworks = false
            bt.clearErrors()
            wifi.clearErrors()
        }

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
                        id: btTile
                        readonly property bool on: bt.state === "on"
                        readonly property var linked: bt.devices.filter(d => d.connected)
                        readonly property string status: bt.state === "unavailable" ? "No adapter"
                            : bt.state === "blocked" ? "Hardware switch"
                            : !on ? "Off"
                            : linked.length === 0 ? "On"
                            : linked.length === 1 ? linked[0].name : linked.length + " connected"
                        Layout.preferredWidth: 108
                        Layout.maximumWidth: 108

                        RowLayout {
                            spacing: 0

                            PlasmaComponents.Button {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 48
                                icon.name: btTile.on ? "network-bluetooth-activated" : "network-bluetooth"
                                checked: btTile.on
                                enabled: btTile.on || bt.state === "off"
                                onClicked: bt.toggle()
                                Accessible.name: "Bluetooth: " + btTile.status
                            }
                            PlasmaComponents.ToolButton {
                                Layout.preferredHeight: 48
                                enabled: btTile.on
                                icon.name: button.showDevices ? "arrow-up" : "arrow-down"
                                onClicked: {
                                    button.showDevices = !button.showDevices
                                    button.showOutputs = false
                                    button.showNetworks = false
                                }
                                Accessible.name: "Bluetooth devices"
                            }
                        }
                        PlasmaComponents.Label {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            text: "Bluetooth"
                        }
                        PlasmaComponents.Label {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            elide: Text.ElideRight
                            opacity: 0.7
                            text: btTile.status
                        }
                    }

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

                    ColumnLayout {
                        id: wifiTile
                        readonly property bool on: wifi.state === "on"
                        readonly property var current: wifi.networks.find(n => n.connected || n.connecting)
                        readonly property string status: wifi.state === "unavailable" ? "No adapter"
                            : wifi.state === "blocked" ? "Hardware switch"
                            : !on ? "Off"
                            : !current ? "Not connected"
                            : current.connecting ? "Connecting…" : current.ssid
                        Layout.preferredWidth: 108
                        Layout.maximumWidth: 108

                        RowLayout {
                            spacing: 0

                            PlasmaComponents.Button {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 48
                                icon.name: wifiTile.on ? "network-wireless" : "network-wireless-disconnected"
                                checked: wifiTile.on
                                enabled: wifiTile.on || wifi.state === "off"
                                onClicked: wifi.toggle()
                                Accessible.name: "Wi-Fi: " + wifiTile.status
                            }
                            PlasmaComponents.ToolButton {
                                Layout.preferredHeight: 48
                                enabled: wifiTile.on
                                icon.name: button.showNetworks ? "arrow-up" : "arrow-down"
                                onClicked: {
                                    button.showNetworks = !button.showNetworks
                                    button.showDevices = false
                                    button.showOutputs = false
                                }
                                Accessible.name: "Wi-Fi networks"
                            }
                        }
                        PlasmaComponents.Label {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            text: "Wi-Fi"
                        }
                        PlasmaComponents.Label {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            elide: Text.ElideRight
                            textFormat: Text.PlainText
                            opacity: 0.7
                            text: wifiTile.status
                        }
                    }
                }

                ListView {
                    id: networkList
                    visible: button.showNetworks && wifiTile.on
                    Layout.fillWidth: true
                    Layout.preferredHeight: Math.min(contentHeight, 240)
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    model: networkModel
                    QQC.ScrollBar.vertical: PlasmaComponents.ScrollBar {}
                    delegate: PlasmaComponents.ItemDelegate {
                        required property var model
                        width: networkList.width
                        enabled: model.supported
                        // Network names come from strangers: ItemDelegate text must not be read as markup.
                        text: model.ssid.replace(/</g, "‹") + " · " + (model.connected ? "Connected"
                            : model.connecting ? "Connecting…"
                            : model.error ? "Couldn’t connect"
                            : !model.supported ? "Use System Settings"
                            : model.saved ? "Saved" : model.secured ? "Secured" : "Open")
                        icon.name: "network-wireless-signal-" + ["none", "weak", "ok", "good", "excellent"][model.strength]
                        highlighted: model.connected
                        onClicked: wifi.toggleNetwork(model.ssid)
                    }
                }

                PlasmaComponents.Label {
                    visible: networkList.visible && networkModel.count === 0
                    text: "Searching…"
                }

                PlasmaComponents.Label {
                    visible: button.showDevices && btTile.on && bt.devices.length === 0
                    text: "No paired devices"
                }

                Repeater {
                    model: button.showDevices && btTile.on ? bt.devices : []
                    delegate: PlasmaComponents.ItemDelegate {
                        required property var modelData
                        Layout.fillWidth: true
                        text: modelData.name + " · " + (modelData.busy || modelData.error
                            || (modelData.connected ? "Connected" : "Not connected"))
                        icon.name: modelData.icon || "network-bluetooth"
                        highlighted: modelData.connected
                        onClicked: bt.toggleDevice(modelData.address)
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
                        onClicked: {
                            button.showOutputs = !button.showOutputs
                            button.showDevices = false
                            button.showNetworks = false
                        }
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
