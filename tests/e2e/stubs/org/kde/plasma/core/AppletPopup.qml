import QtQuick
import QtQuick.Window
import QtQuick.Layouts
import org.kde.plasma.plasmoid
Window {
    property Item visualParent
    property Item mainItem
    property int popupDirection
    property int margin
    property bool hideOnWindowDeactivate
    x: 100
    y: 100
    flags: Qt.FramelessWindowHint
    width: mainItem ? mainItem.Layout.preferredWidth : 1
    height: mainItem ? mainItem.Layout.preferredHeight : 1
    Component.onCompleted: {
        mainItem.parent = contentItem;
        mainItem.anchors.fill = contentItem;
        Plasmoid.popup = this;
    }
}
