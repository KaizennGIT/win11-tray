import QtQuick
import QtQuick.Layouts
import org.kde.plasma.components as PlasmaComponents

// One Quick Settings tile: toggle button, optional expand arrow, title and status.
ColumnLayout {
    id: tile
    property string title
    property string status
    property string iconName
    property bool checked: false
    property bool canToggle: true
    property string arrowName // set to show the expand arrow
    property bool canExpand: false
    property bool expanded: false
    signal toggled()
    signal arrowClicked()

    Layout.preferredWidth: 108
    Layout.maximumWidth: 108

    RowLayout {
        spacing: 0

        PlasmaComponents.Button {
            Layout.fillWidth: true
            Layout.preferredHeight: 48
            icon.name: tile.iconName
            checked: tile.checked
            enabled: tile.canToggle
            onClicked: tile.toggled()
            Accessible.name: tile.title + ": " + tile.status
        }
        PlasmaComponents.ToolButton {
            visible: tile.arrowName !== ""
            Layout.preferredHeight: 48
            enabled: tile.canExpand
            icon.name: tile.expanded ? "arrow-up" : "arrow-down"
            onClicked: tile.arrowClicked()
            Accessible.name: tile.arrowName
        }
    }
    PlasmaComponents.Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignHCenter
        text: tile.title
    }
    PlasmaComponents.Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignHCenter
        elide: Text.ElideRight
        // Device and network names come from strangers.
        textFormat: Text.PlainText
        opacity: 0.7
        text: tile.status
    }
}
