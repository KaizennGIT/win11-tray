// The panel window. Prints where everything is 10 times a second for drag.py.
import QtQuick
import QtQuick.Window
import org.kde.plasma.plasmoid

Window {
    x: 100
    y: 400
    width: 400
    height: 40
    visible: true
    Loader { id: applet; source: "main.qml" }

    function walk(item, state) {
        if (!item.visible)
            return;
        const p = item.mapToGlobal(0, 0);
        const box = { x: p.x, y: p.y, w: item.width, h: item.height };
        if (item.appId !== undefined && item.inOverflow !== undefined)
            state.icons[item.appId] = Object.assign({ flyout: item.inOverflow }, box);
        if (item.wasOpen !== undefined)
            state.chevron = box;
        if (item.objectName === "insertLine")
            state.lines.push(box);
        if (item.objectName === "pinBadge")
            state.badges.push(Object.assign({ unpin: item.unpin }, box));
        for (let i = 0; i < item.children.length; ++i)
            walk(item.children[i], state);
    }

    Timer {
        interval: 100
        running: true
        repeat: true
        onTriggered: {
            const state = { icons: {}, lines: [], badges: [], hidden: Array.from(Plasmoid.configuration.hiddenIds),
                            saved: Array.from(Plasmoid.configuration.itemOrder) };
            walk(applet.item.representation, state);
            const popup = Plasmoid.popup;
            if (popup && popup.visible) {
                state.popup = { x: popup.x, y: popup.y };
                walk(popup.mainItem, state);
            }
            console.log("STATE " + JSON.stringify(state));
        }
    }
}
