import QtQuick
Item {
    id: applet
    property var preferredRepresentation
    property Component fullRepresentation
    property alias representation: loader.item
    Loader { id: loader; sourceComponent: applet.fullRepresentation }
}
