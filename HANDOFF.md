# Handoff (paste into a new chat)

**Project:** Windows 11-style tray + Quick Settings for KDE Plasma 6, written from scratch.
**Target:** Fedora desktop, Plasma 6, Wayland. Folder: ~/win11-tray
**Shape:** plasmoid (`package/`) + own C++ QML plugin (`src/`). Stock tray code is not used;
KDE's StatusNotifierWatcher service is.
**How I like help:** command-for-command steps, explain the why, mentor tone, flag problems first.
**Repo:** https://github.com/KaizennGIT/win11-tray
**Out of scope:** clock, calendar, notifications.

## Status
v0.4.0: drag to reorder, and drag between the taskbar and the `^` flyout (drop on `^` hides;
drop on the flyout or an icon in it moves it there). Order is saved in `itemOrder`; closed apps keep
their slot. Fixed: the flyout was sized from every hidden id, including closed apps.
v0.3.2 (confirmed on the panel): icons, tooltips, clicks, menus, `^` overflow, sizing.

v0.4.0 confirmed on the real desktop (Plasma 6, Wayland): reorder, drag to/from the flyout, no stray clicks.
Flyout is a fixed 156 px wide grid (5 columns) that grows by rows; its size comes from the count, not the contents.

## Next
1. Light/dark check, scroll, more icon states (small); flyout hint text should mention dragging
2. Quick Settings (volume first, via PulseAudioQt)
3. Windows 11 styling

## Files
- src/tray.h, src/tray.cpp: D-Bus model and menus (needs cmake build + sudo install after edits)
- package/contents/ui/main.qml, TrayIcon.qml: panel row and overflow (upgrade package + restart)
- package/contents/config/main.xml: saved settings
- tests/: `dbus-run-session python3 tests/fake_tray.py` (C++ side only)

## Drag design notes (hard-won, don't undo)
- The system drag is owned by one long-lived item in main.qml (`dragSource`), never by an icon:
  an app quitting deletes its icon, and a deleted drag source/handler aborts Qt.
- Start it with `Qt.callLater` from the DragHandler, not inside the handler (the drag runs a
  nested event loop). Assign `Drag.active`, never bind it (a binding restarted the drag).
- Don't trust `drag.source` or the mime data mid-drag: they changed once rows moved. The dragged
  app id is stored in `draggedId` at drag start. A handler counts only if its icon got the press
  (`pressedHere`), because the system drag swallows the release and another icon's handler fired.
- Don't use `MouseArea.drag.target`: it segfaulted Qt 6.4 when the system drag took over.
- Order lives in C++ (`TrayModel::move`, `commitOrder`), because clicks use the row number.

## Known gaps
Icons that draw their own menu can now be hidden by dragging (right-click still can't).
Two icons sharing an app id (some Flatpak Electron apps) share one slot and one hide setting.
No scroll; menus use the Plasma widget style, not Windows 11 yet; lazy submenus may be empty; no Wayland activation token
(a clicked app may not come to the front); horizontal panels only.

## Update the install
    cmake --build build && sudo cmake --install build
    kpackagetool6 --type Plasma/Applet --upgrade package
    systemctl --user restart plasma-plasmashell
