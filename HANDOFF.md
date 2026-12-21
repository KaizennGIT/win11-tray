# Handoff (paste into a new chat)

**Project:** Windows 11-style tray + Quick Settings for KDE Plasma 6, written from scratch.
**Target:** Fedora 44, Plasma 6.8, Wayland. Folder: ~/win11-tray
**Shape:** plasmoid (`package/`) + own C++ QML plugin (`src/`). Stock tray code is not used;
KDE's StatusNotifierWatcher service is.
**Out of scope:** clock, calendar, notifications.

## Status
v0.1: tray icons, tooltips, left and middle click.

## Next
1. v0.2 right-click menus (DBusMenu)
2. Overflow menu, reorder, hide icons
3. Quick Settings

## Known gaps
No right-click or scroll; menu-only apps ignore left click; no Wayland activation token
(a clicked app may not come to the front); horizontal panels only.

## Update the install
    cmake --build build && sudo cmake --install build
    kpackagetool6 --type Plasma/Applet --upgrade package
    systemctl --user restart plasma-plasmashell
