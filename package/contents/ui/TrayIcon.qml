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
    property var shell // the PlasmoidItem in main.qml
    property bool pressedHere: false
    property var snapshot // picture for the drag cursor, grabbed on press
    property bool inOverflow: false

    // Each icon lives in exactly one place: the panel or the overflow flyout.
    visible: (Plasmoid.configuration.hiddenIds.indexOf(appId) >= 0) === inOverflow
    implicitWidth: inOverflow ? 40 : 28
    implicitHeight: inOverflow ? 36 : 32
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
        id: picture
        anchors.centerIn: parent
        width: cell.inOverflow ? 17 : 14
        height: width
        roundToIconSize: false // else Kirigami snaps 17 down to 16
        source: cell.iconSource
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.MiddleButton | Qt.RightButton
        onPressed: {
            cell.pressedHere = true;
            picture.grabToImage(result => cell.snapshot = result);
        }
        onReleased: cell.pressedHere = false
        // The app decides what scrolling does; many ignore it.
        onWheel: event => {
            const horizontal = Math.abs(event.angleDelta.x) > Math.abs(event.angleDelta.y);
            cell.tray.scroll(cell.index, horizontal ? event.angleDelta.x : event.angleDelta.y, horizontal);
        }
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

    // target: null because the layout owns the icon's position; this only detects the drag.
    // (MouseArea's own drag.target crashed Qt 6.4 when the system drag took over.)
    DragHandler {
        id: dragger
        target: null
        acceptedButtons: Qt.LeftButton
        enabled: cell.appId !== ""
        // Only for the icon that got the press: a system drag swallows the mouse release, and
        // afterwards another icon's handler fired on the stale event and started a second drag.
        onActiveChanged: {
            if (active && cell.pressedHere && !cell.shell.dragging) {
                cell.pressedHere = false;
                // Leave this handler first: the drag runs its own event loop, and an icon
                // deleted while its handler is still running (app quit) aborts Qt.
                Qt.callLater(cell.shell.startDrag, cell.appId, cell.snapshot ? cell.snapshot.url : "");
            }
        }
    }
    DropArea {
        id: target
        anchors.fill: parent
        keys: ["application/x-win11tray"]
        // Same side: shuffle live. Other side: outline the slot and move on drop.
        property bool fromOtherSide: false
        onEntered: drag => {
            const id = cell.shell.dragId();
            fromOtherSide = id !== "" && cell.shell.inFlyout(id) !== cell.inOverflow;
            if (id && !fromOtherSide)
                cell.tray.move(cell.tray.rowOf(id), cell.index);
        }
        onExited: fromOtherSide = false
        onDropped: drop => {
            fromOtherSide = false;
            const id = cell.shell.dragId();
            if (id)
                cell.shell.dropIcon(id, cell.inOverflow, cell.index);
        }
    }
    Rectangle {
        anchors.fill: parent
        radius: 4
        color: "transparent"
        border.color: Kirigami.Theme.textColor
        visible: target.containsDrag && target.fromOtherSide
    }
}
