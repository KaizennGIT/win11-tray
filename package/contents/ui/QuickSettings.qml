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

    // One mouse notch (120) = 5%. Touchpads send small pieces, so save up the remainder.
    property int wheelRest: 0
    function wheelVolume(delta) {
        if (!volume.available)
            return
        wheelRest += delta
        const steps = Math.trunc(wheelRest / 24)
        wheelRest -= steps * 24
        if (steps)
            volume.percent = Math.max(0, Math.min(100, volume.percent + steps))
    }
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.NoButton // clicks still reach the button
        onWheel: event => button.wheelVolume(event.angleDelta.y)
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

                    Tile {
                        id: btTile
                        readonly property bool on: bt.state === "on"
                        readonly property var linked: bt.devices.filter(d => d.connected)
                        title: "Bluetooth"
                        status: bt.state === "unavailable" ? "No adapter"
                            : bt.state === "blocked" ? "Hardware switch"
                            : !on ? "Off"
                            : linked.length === 0 ? "On"
                            : linked.length === 1 ? linked[0].name : linked.length + " connected"
                        iconName: on ? "network-bluetooth-activated" : "network-bluetooth"
                        checked: on
                        canToggle: on || bt.state === "off"
                        arrowName: "Bluetooth devices"
                        canExpand: on
                        expanded: button.showDevices
                        onToggled: bt.toggle()
                        onArrowClicked: {
                            button.showDevices = !button.showDevices
                            button.showOutputs = false
                            button.showNetworks = false
                        }
                    }

                    Tile {
                        readonly property bool lit: night.state === "on" || night.state === "waiting"
                        title: "Night Light"
                        status: ({ unavailable: "Not set up", on: "On",
                            waiting: "On at night", suspended: "Suspended",
                            elsewhere: "Suspended elsewhere" })[night.state]
                        iconName: lit ? "redshift-status-on" : "redshift-status-off"
                        checked: lit
                        canToggle: lit || night.state === "suspended"
                        onToggled: night.toggle()
                    }

                    Tile {
                        id: wifiTile
                        readonly property bool on: wifi.state === "on"
                        readonly property var current: wifi.networks.find(n => n.connected || n.connecting)
                        title: "Wi-Fi"
                        status: wifi.state === "unavailable" ? "No adapter"
                            : wifi.state === "blocked" ? "Hardware switch"
                            : !on ? "Off"
                            : !current ? "Not connected"
                            : current.connecting ? "Connecting…" : current.ssid
                        iconName: on ? "network-wireless" : "network-wireless-disconnected"
                        checked: on
                        canToggle: on || wifi.state === "off"
                        arrowName: "Wi-Fi networks"
                        canExpand: on
                        expanded: button.showNetworks
                        onToggled: wifi.toggle()
                        onArrowClicked: {
                            button.showNetworks = !button.showNetworks
                            button.showDevices = false
                            button.showOutputs = false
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
                        // Device names come from strangers too.
                        text: modelData.name.replace(/</g, "‹") + " · " + (modelData.busy || modelData.error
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
                        MouseArea { // same scroll step as the panel icon
                            anchors.fill: parent
                            acceptedButtons: Qt.NoButton
                            onWheel: event => button.wheelVolume(event.angleDelta.y)
                        }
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
