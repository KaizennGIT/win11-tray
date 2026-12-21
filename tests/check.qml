import QtQuick
import io.github.kaizenngit.tray

Item {
    TrayModel { id: tray }
    Repeater {
        id: rows
        model: tray
        Item {
            required property string label
            required property var iconSource
            Timer {
                interval: 500; running: true
                onTriggered: {
                    console.log("got", label, iconSource)
                    tray.activate(0, 3, 4)
                    quit.start()
                }
            }
        }
    }
    Timer { id: quit; interval: 500; onTriggered: Qt.exit(0) }
    Timer { interval: 5000; running: true; onTriggered: Qt.exit(1) }
}
