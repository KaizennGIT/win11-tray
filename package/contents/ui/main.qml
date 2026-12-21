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
        onExtraTriggered: appId => {
            const list = Array.from(Plasmoid.configuration.hiddenIds);
            const at = list.indexOf(appId);
            if (at < 0)
                list.push(appId);
            else
                list.splice(at, 1);
            Plasmoid.configuration.hiddenIds = list;
        }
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
            icon.name: "arrow-up"
            Layout.preferredWidth: 24
            onPressed: wasOpen = overflow.visible
            onClicked: overflow.visible = !wasOpen
        }

        Repeater {
            model: root.trayModel
            delegate: TrayIcon { tray: root.trayModel }
        }

        PlasmaCore.Dialog {
            id: overflow
            visualParent: chevron
            location: Plasmoid.location
            type: PlasmaCore.Dialog.PopupMenu
            hideOnWindowDeactivate: true

            // Size comes from the hidden-icon count, not from the contents, so it
            // can be worked out while the flyout is still closed.
            mainItem: Item {
                id: flyout
                readonly property int count: Plasmoid.configuration.hiddenIds.length
                readonly property int rows: Math.max(1, Math.ceil(count / 5))
                readonly property int fixedWidth: 156
                readonly property int fixedHeight: rows * 34 + 6

                width: fixedWidth
                height: fixedHeight
                Layout.minimumWidth: fixedWidth
                Layout.maximumWidth: fixedWidth
                Layout.minimumHeight: fixedHeight
                Layout.maximumHeight: fixedHeight

                Grid {
                    x: 4
                    y: 4
                    columns: 5
                    spacing: 2
                    Repeater {
                        model: root.trayModel
                        delegate: TrayIcon {
                            tray: root.trayModel
                            inOverflow: true
                        }
                    }
                }
                PlasmaComponents.Label {
                    anchors.fill: parent
                    visible: flyout.count === 0
                    text: "Right-click an icon to hide it"
                    wrapMode: Text.WordWrap
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
    }
}
