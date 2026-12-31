pragma Singleton
import QtQuick
QtObject {
    property QtObject configuration: QtObject {
        property var hiddenIds: []
        property var itemOrder: []
    }
    property int location: 0
    property var popup // set by the stand-in AppletPopup
}
