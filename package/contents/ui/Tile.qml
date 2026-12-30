import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami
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

    Layout.preferredWidth: 116
    Layout.maximumWidth: 116

    // One half of the tile. Drawn here because the Plasma theme's buttons can't be restyled.
    // Colors come from the theme, so light, dark and accent color follow along.
    component Half: T.Button {
        id: half
        property bool leftEnd: true
        property bool rightEnd: true
        readonly property color ink: tile.checked ? Kirigami.Theme.highlightedTextColor : Kirigami.Theme.textColor

        Layout.preferredHeight: 56
        hoverEnabled: true
        opacity: enabled ? 1 : 0.4

        background: Rectangle {
            readonly property color accent: Kirigami.Theme.highlightColor
            color: tile.checked
                ? (half.down ? Qt.darker(accent, 1.15) : half.hovered ? Qt.lighter(accent, 1.1) : accent)
                : Qt.alpha(Kirigami.Theme.textColor, half.down ? 0.05 : half.hovered ? 0.14 : 0.08)
            topLeftRadius: half.leftEnd ? 6 : 0
            bottomLeftRadius: half.leftEnd ? 6 : 0
            topRightRadius: half.rightEnd ? 6 : 0
            bottomRightRadius: half.rightEnd ? 6 : 0
            border.width: half.visualFocus ? 2 : 0
            border.color: half.ink
        }
        contentItem: Item {
            Kirigami.Icon {
                anchors.centerIn: parent
                width: half.leftEnd ? 24 : 22 // main icon grows with the tile, arrow doesn't
                height: width
                roundToIconSize: false
                source: half.icon.name
                isMask: true // one flat color; Breeze's icons here are single-shape
                color: half.ink
            }
        }
    }

    RowLayout {
        spacing: 1 // the divider between the two halves

        Half {
            Layout.fillWidth: true
            rightEnd: tile.arrowName === ""
            icon.name: tile.iconName
            enabled: tile.canToggle
            onClicked: tile.toggled()
            Accessible.name: tile.title + ": " + tile.status
            Accessible.checkable: true
            Accessible.checked: tile.checked
        }
        Half {
            visible: tile.arrowName !== ""
            Layout.preferredWidth: 36
            leftEnd: false
            enabled: tile.canExpand
            icon.name: tile.expanded ? "arrow-up" : "arrow-down"
            onClicked: tile.arrowClicked()
            Accessible.name: tile.arrowName
        }
    }
    PlasmaComponents.Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignHCenter
        textFormat: Text.PlainText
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
