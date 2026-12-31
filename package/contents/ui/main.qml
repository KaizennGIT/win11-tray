import QtQuick
import QtQuick.Layouts
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.components as PlasmaComponents
import org.kde.kirigami as Kirigami
import io.github.kaizenngit.tray

PlasmoidItem {
    id: root
    preferredRepresentation: fullRepresentation

    // One model shared by the panel row and the overflow flyout.
    readonly property TrayModel trayModel: TrayModel {
        order: Plasmoid.configuration.itemOrder
        onOrderChanged: Plasmoid.configuration.itemOrder = order
        onExtraTriggered: appId => root.setHidden(appId, Plasmoid.configuration.hiddenIds.indexOf(appId) < 0)
    }

    property bool dragging: false

    // The system drag belongs to this long-lived item, not to an icon: if an app quits
    // mid-drag its icon is deleted, and a deleted drag source crashed Qt.
    Item {
        id: dragSource
        Drag.dragType: Drag.Automatic // a real system drag, so it can cross into the flyout window
        Drag.supportedActions: Qt.MoveAction
        Drag.hotSpot: Qt.point(8, 8)
        Drag.onDragFinished: {
            root.dragging = false;
            root.trayModel.commitOrder();
        }
    }

    function startDrag(appId, image) {
        if (dragging)
            return;
        draggedId = appId;
        dragging = true;
        dragSource.Drag.mimeData = { "application/x-win11tray": appId };
        dragSource.Drag.imageSource = image;
        dragSource.Drag.active = true; // assigned, not bound: a binding restarted the drag
    }

    function setHidden(appId, hidden) {
        const list = Array.from(Plasmoid.configuration.hiddenIds);
        const at = list.indexOf(appId);
        if (!appId || (at >= 0) === hidden)
            return;
        if (hidden)
            list.push(appId);
        else
            list.splice(at, 1);
        Plasmoid.configuration.hiddenIds = list;
    }

    // The icon being dragged. Recorded at drag start because Qt's own view of it (drag.source,
    // the mime data) changed mid-drag once icons shuffled, and can't be relied on across windows.
    property string draggedId: ""

    function dragId() {
        return dragging && trayModel.rowOf(draggedId) >= 0 ? draggedId : "";
    }

    function inFlyout(id) {
        return Plasmoid.configuration.hiddenIds.indexOf(id) >= 0;
    }

    // Would dropping the dragged icon there move it to the other area?
    function willMove(hide) {
        return dragging && inFlyout(draggedId) !== hide;
    }

    // at = model row to insert before (the row count means the end), or -1 to keep its slot.
    function dropIcon(id, hide, at) {
        const from = trayModel.rowOf(id);
        if (at >= 0)
            trayModel.move(from, from < at ? at - 1 : at);
        setHidden(id, hide);
    }

    fullRepresentation: RowLayout {
        // The panel only resizes reliably when all three width hints follow the content.
        Layout.minimumWidth: implicitWidth
        Layout.preferredWidth: implicitWidth
        Layout.maximumWidth: implicitWidth
        spacing: 2

        PlasmaComponents.ToolButton {
            id: chevron
            property bool wasOpen: false
            Accessible.name: "Show hidden icons"
            Layout.preferredWidth: 24
            onPressed: wasOpen = overflow.visible
            onClicked: overflow.visible = !wasOpen

            // The arrow turns over while the flyout is open.
            contentItem: Item {
                implicitWidth: 16
                implicitHeight: 16
                Kirigami.Icon {
                    anchors.centerIn: parent
                    width: 14
                    height: 14
                    roundToIconSize: false
                    source: Plasmoid.location === PlasmaCore.Types.TopEdge ? "arrow-down" : "arrow-up"
                    rotation: overflow.visible ? 180 : 0
                    Behavior on rotation {
                        NumberAnimation { duration: Kirigami.Units.longDuration }
                    }
                }
            }

            // Drag over ^ opens the flyout; dropping on ^ moves the icon to the other area.
            DropArea {
                id: chevronDrop
                anchors.fill: parent
                keys: ["application/x-win11tray"]
                onEntered: drag => {
                    if (root.dragId())
                        overflow.visible = true;
                }
                onDropped: drop => {
                    const id = root.dragId();
                    if (id)
                        root.dropIcon(id, !root.inFlyout(id), -1);
                }
            }
            PinBadge {
                anchors.top: parent.top
                anchors.right: parent.right
                visible: chevronDrop.containsDrag && root.dragging
                unpin: !root.inFlyout(root.draggedId)
            }
        }

        Repeater {
            model: root.trayModel
            delegate: TrayIcon {
                tray: root.trayModel
                shell: root
            }
        }

        QuickSettings {}

        PlasmaCore.AppletPopup {
            id: overflow
            visualParent: chevron
            popupDirection: Plasmoid.location === PlasmaCore.Types.TopEdge ? Qt.BottomEdge : Qt.TopEdge
            margin: 12
            hideOnWindowDeactivate: !root.dragging // closing mid-drag would lose the target

            // Size comes from the hidden-icon count, not from the contents, so it
            // can be worked out while the flyout is still closed.
            mainItem: Item {
                id: flyout
                // Count running apps only; hiddenIds also remembers closed ones.
                readonly property int count: root.trayModel.appIds.filter(id => Plasmoid.configuration.hiddenIds.indexOf(id) >= 0).length
                // As wide as the icons in it, up to 5 per row. 40 px cells with 2 px between.
                readonly property int columns: Math.max(1, Math.min(count, 5))
                readonly property int rows: Math.max(1, Math.ceil(count / 5))
                readonly property int fixedWidth: count === 0 ? 180 : columns * 42 + 6
                readonly property int fixedHeight: count === 0 ? 48 : rows * 38 + 6

                Layout.preferredWidth: fixedWidth
                Layout.preferredHeight: fixedHeight
                Layout.minimumWidth: fixedWidth
                Layout.maximumWidth: fixedWidth
                Layout.minimumHeight: fixedHeight
                Layout.maximumHeight: fixedHeight

                // Empty flyout space; the icons' own drop areas sit on top of this.
                DropArea {
                    id: emptySpace
                    anchors.fill: parent
                    keys: ["application/x-win11tray"]
                    onDropped: drop => {
                        const id = root.dragId();
                        if (id)
                            root.dropIcon(id, true, root.trayModel.rowCount());
                    }
                }

                Grid {
                    x: 4
                    y: 4
                    columns: flyout.columns
                    spacing: 2
                    Repeater {
                        model: root.trayModel
                        delegate: TrayIcon {
                            tray: root.trayModel
                            shell: root
                            inOverflow: true
                        }
                    }
                }
                // Over empty space the icon goes to the end: line after the last one.
                Rectangle {
                    id: endLine
                    objectName: "insertLine"
                    visible: emptySpace.containsDrag && flyout.count > 0
                    x: 2 + ((flyout.count - 1) % 5 + 1) * 42
                    y: 11 + (flyout.rows - 1) * 38
                    width: 2
                    height: 22
                    radius: 1
                    color: Kirigami.Theme.highlightColor
                }
                PinBadge {
                    visible: endLine.visible && root.willMove(true)
                    unpin: true
                    x: endLine.x - width
                    y: 4 + (flyout.rows - 1) * 38
                }
                PlasmaComponents.Label {
                    anchors.fill: parent
                    visible: flyout.count === 0
                    text: "Drag an icon here to hide it"
                    wrapMode: Text.WordWrap
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
    }
}
