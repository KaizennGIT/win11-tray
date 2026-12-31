import QtQuick
import org.kde.kirigami as Kirigami

// Shown mid-drag when the drop would move the icon between the taskbar and the flyout.
Rectangle {
    property bool unpin: false // true: it goes to the flyout
    objectName: "pinBadge"
    width: 12
    height: 12
    radius: 6
    color: Kirigami.Theme.backgroundColor
    border.width: 1
    border.color: Kirigami.Theme.highlightColor
    Kirigami.Icon {
        anchors.fill: parent
        anchors.margins: 1
        roundToIconSize: false
        source: parent.unpin ? "window-unpin" : "window-pin"
    }
}
