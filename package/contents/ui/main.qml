import QtQuick
import QtQuick.Layouts
import QtQuick.Window
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import org.kde.kirigami as Kirigami
import io.github.kaizenngit.tray

PlasmoidItem {
    preferredRepresentation: fullRepresentation

    fullRepresentation: RowLayout {
        Layout.minimumWidth: implicitWidth
        spacing: 2

        Repeater {
            model: TrayModel { id: tray }

            delegate: PlasmaCore.ToolTipArea {
                id: cell
                required property int index
                required property var iconSource
                required property string label
                required property string detail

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
                        if (event.button === Qt.LeftButton)
                            tray.activate(cell.index, p.x, p.y, cell.Window.window);
                        else if (event.button === Qt.RightButton)
                            tray.showMenu(cell.index, p.x, p.y, cell.Window.window);
                        else
                            tray.secondaryActivate(cell.index, p.x, p.y);
                    }
                }
            }
        }
    }
}
