import QtQuick
import QtQuick.Window
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import org.kde.kirigami as Kirigami

PlasmaCore.ToolTipArea {
    id: cell
    required property int index
    required property var iconSource
    required property string label
    required property string detail
    required property string appId
    property var tray
    property bool inOverflow: false

    // Each icon lives in exactly one place: the panel or the overflow flyout.
    visible: (Plasmoid.configuration.hiddenIds.indexOf(appId) >= 0) === inOverflow
    implicitWidth: 28
    implicitHeight: 32
    mainText: label
    subText: detail
    textFormat: Text.PlainText

    Rectangle {
        anchors.fill: parent
        radius: 4
        color: Kirigami.Theme.textColor
        opacity: mouse.pressed ? 0.06 : mouse.containsMouse ? 0.1 : 0
    }
    Kirigami.Icon {
        anchors.centerIn: parent
        width: 16
        height: 16
        source: cell.iconSource
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.MiddleButton | Qt.RightButton
        onClicked: event => {
            const p = mapToGlobal(event.x, event.y);
            const extra = cell.inOverflow ? "Show on taskbar" : "Hide icon";
            if (event.button === Qt.LeftButton)
                cell.tray.activate(cell.index, p.x, p.y, cell.Window.window, extra);
            else if (event.button === Qt.RightButton)
                cell.tray.showMenu(cell.index, p.x, p.y, cell.Window.window, extra);
            else
                cell.tray.secondaryActivate(cell.index, p.x, p.y);
        }
    }
}
