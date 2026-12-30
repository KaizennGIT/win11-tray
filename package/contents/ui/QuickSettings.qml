import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC
import QtQml.Models
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.components as PlasmaComponents
import org.kde.kirigami as Kirigami
import io.github.kaizenngit.tray

// The panel button and the floating Quick Settings panel it opens.
PlasmaComponents.ToolButton {
    id: button
    property bool wasOpen: false
    property bool showOutputs: false
    property bool showInputs: false
    property bool showDevices: false
    property bool showNetworks: false

    readonly property string volumeIcon: !speaker.available || speaker.muted || speaker.percent === 0 ? "audio-volume-muted"
        : speaker.percent < 34 ? "audio-volume-low"
        : speaker.percent < 67 ? "audio-volume-medium" : "audio-volume-high"

    // Network and volume side by side in one button, like Windows.
    contentItem: RowLayout {
        spacing: 8
        Kirigami.Icon {
            Layout.preferredWidth: 24
            Layout.preferredHeight: 24
            roundToIconSize: false
            source: wifi.icon
        }
        Kirigami.Icon {
            Layout.preferredWidth: 24
            Layout.preferredHeight: 24
            roundToIconSize: false
            source: button.volumeIcon
        }
        // Laptops only: hidden items take no space in a layout.
        Kirigami.Icon {
            visible: battery.present
            Layout.preferredWidth: 24
            Layout.preferredHeight: 24
            roundToIconSize: false
            source: battery.icon
        }
        PlasmaComponents.Label {
            visible: battery.present
            text: battery.percent + "%"
        }
    }
    Accessible.name: "Quick Settings"
    onPressed: wasOpen = panel.visible
    onClicked: panel.visible = !wasOpen

    Volume {
        id: speaker
    }

    Volume {
        id: mic
        input: true
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.NoButton // clicks still reach the button
        onWheel: event => speaker.wheel(event.angleDelta.y)
    }

    NightLight {
        id: night
    }

    Bluetooth {
        id: bt
    }

    PowerMode {
        id: power
    }

    Battery {
        id: battery
    }

    Brightness {
        id: screens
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

    // Plasma's own popup window: `margin` is the floating gap from the panel and screen edges.
    PlasmaCore.AppletPopup {
        id: panel
        visualParent: button
        popupDirection: Plasmoid.location === PlasmaCore.Types.TopEdge ? Qt.BottomEdge : Qt.TopEdge
        margin: 12
        hideOnWindowDeactivate: true
        onVisibleChanged: if (!visible) {
            button.showOutputs = false
            button.showInputs = false
            button.showDevices = false
            button.showNetworks = false
            bt.clearErrors()
            wifi.clearErrors()
        }

        mainItem: Item {
            // The popup writes to width/height itself, so never bind the limits to them:
            // they would lock at the tallest size and the panel could not shrink.
            readonly property int wantedHeight: content.implicitHeight + 24
            Layout.minimumWidth: 384
            Layout.preferredWidth: 384
            Layout.preferredHeight: wantedHeight
            Layout.maximumWidth: 384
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
                            button.showInputs = false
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
                        readonly property bool known: power.profile !== "unavailable"
                        title: "Power mode"
                        status: ({ "power-saver": "Power saver", balanced: "Balanced",
                            performance: "Performance" })[power.profile] || "Unavailable"
                        iconName: "speedometer" // in every Breeze version; the status line names the mode
                        checked: known && power.profile !== "balanced"
                        canToggle: known
                        onToggled: power.next()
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
                            button.showInputs = false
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

                // A count as the model keeps each slider alive while its value changes mid-drag.
                Repeater {
                    model: screens.displays.length
                    delegate: BrightnessRow {
                        required property int index
                        Layout.fillWidth: true
                        control: screens
                        display: screens.displays[index]
                    }
                }

                VolumeRow {
                    Layout.fillWidth: true
                    volume: speaker
                    muteIcon: button.volumeIcon
                    noDevice: "No output device"
                    pickerName: "Choose output device"
                    expanded: button.showOutputs
                    onExpandClicked: {
                        button.showOutputs = !button.showOutputs
                        button.showInputs = false
                        button.showDevices = false
                        button.showNetworks = false
                    }
                }

                VolumeRow {
                    Layout.fillWidth: true
                    volume: mic
                    muteIcon: !mic.available || mic.muted ? "microphone-sensitivity-muted" : "audio-input-microphone"
                    noDevice: "No microphone"
                    pickerName: "Choose microphone"
                    expanded: button.showInputs
                    onExpandClicked: {
                        button.showInputs = !button.showInputs
                        button.showOutputs = false
                        button.showDevices = false
                        button.showNetworks = false
                    }
                }
            }
        }
    }
}
