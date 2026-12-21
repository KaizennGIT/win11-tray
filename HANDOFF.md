# Handoff (paste into a new chat)

**Project:** Windows 11-style tray + Quick Settings for KDE Plasma 6, written from scratch.
**Target:** Fedora desktop, Plasma 6, Wayland. Folder: ~/win11-tray
**Shape:** plasmoid (`package/`) + own C++ QML plugin (`src/`). Stock tray code is not used;
KDE's StatusNotifierWatcher service is.
**Out of scope:** clock, calendar, notifications.

## Status
v0.2: tray icons, tooltips, clicks, right-click menus (v0.1 confirmed on the panel).

## Next
1. Confirm menus work on real apps
2. Overflow menu, reorder, hide icons
3. Quick Settings

## Known gaps
No scroll; menus use the Plasma widget style, not Windows 11 yet; lazy submenus may be empty; no Wayland activation token
(a clicked app may not come to the front); horizontal panels only.

## Update the install
    cmake --build build && sudo cmake --install build
    kpackagetool6 --type Plasma/Applet --upgrade package
    systemctl --user restart plasma-plasmashell
