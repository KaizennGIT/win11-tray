# Handoff (paste into a new chat)

**Project:** Windows 11-style tray + Quick Settings for KDE Plasma 6, written from scratch.
**Target:** Fedora desktop, Plasma 6, Wayland. Folder: ~/win11-tray
**Shape:** plasmoid (`package/`) + own C++ QML plugin (`src/`). Stock tray code is not used;
KDE's StatusNotifierWatcher service is.
**How I like help:** command-for-command steps, explain the why, mentor tone, flag problems first.
**Repo:** https://github.com/KaizennGIT/win11-tray
**Out of scope:** clock, calendar, notifications.

## Status
v0.3.2: icons, tooltips, clicks, menus, `^` overflow with hide/show. v0.3 passed on the panel.
To confirm (0.3.2): panel grows with new icons (0.3.1 fix); overflow flyout was tiny with invisible icons, now sized from hidden count.

## Next
1. Drag to reorder icons (save the order in plasmoid config, like hiddenIds)
2. Quick Settings (volume first, via PulseAudioQt)
3. Windows 11 styling

## Files
- src/tray.h, src/tray.cpp: D-Bus model and menus (needs cmake build + sudo install after edits)
- package/contents/ui/main.qml, TrayIcon.qml: panel row and overflow (upgrade package + restart)
- package/contents/config/main.xml: saved settings
- tests/: `dbus-run-session python3 tests/fake_tray.py` (C++ side only)

## Known gaps
No scroll; menus use the Plasma widget style, not Windows 11 yet; lazy submenus may be empty; no Wayland activation token
(a clicked app may not come to the front); horizontal panels only.

## Update the install
    cmake --build build && sudo cmake --install build
    kpackagetool6 --type Plasma/Applet --upgrade package
    systemctl --user restart plasma-plasmashell
