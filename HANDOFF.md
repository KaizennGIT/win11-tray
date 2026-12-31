# Handoff (paste into a new chat)

**Project:** Windows 11-style tray + Quick Settings for KDE Plasma 6, written from scratch.
**Target:** Fedora desktop, Plasma 6, Wayland. Folder: ~/win11-tray
**Shape:** plasmoid (`package/`) + own C++ QML plugin (`src/`). Stock tray code is not used;
KDE's StatusNotifierWatcher service is.
**How I like help:** command-for-command steps (no assumed knowledge), explain the why, casual mentor
tone, flag problems BEFORE building. If debugging goes in circles: stop, diagnose why, offer
"keep patching vs start fresh", and let me decide. Don't suggest `grub2-mkconfig` unless truly needed.
**Repo:** https://github.com/KaizennGIT/win11-tray
**Out of scope:** clock, calendar, notifications.

## Status
**Current:** v0.16.1 confirmed and pushed. v0.17.0 confirmed. v0.17.1 delivered, NOT yet tested on the real desktop.
Laptop setup: `INSTALL.md`.
**v0.17.1**: pin/unpin badge (`PinBadge.qml`) during a drag, only when the drop would move the icon
between panel and flyout. Sits inside the hovered icon's cell (or on `^`, or left of the end line).
An empty flyout shows none. QML only, no rebuild.
Dropping on `^` now moves the icon to the other area: panel icon hides, flyout icon gets pinned
(old slot either way). That change is v0.17.2.
**v0.17.0** (confirmed): insertion line while dragging; icons stay put until the drop. Replaces live shuffle
(decided: no toggle, no settings page). Drop areas cover the 2 px gaps. Dropping on empty flyout space
puts the icon at the end; dropping on `^` keeps its old slot. QML only, no rebuild.
**v0.16.1** (confirmed): icon sizes: panel icons and arrow 16 -> 14 px,
flyout 22 -> 17 px, Quick Settings button 16 -> 24 px (Breeze art has padding).
Tiles 108x48 -> 116x56, tile icons 22 -> 24 px, popup 360 -> 384 px wide.
**v0.16.0** (confirmed): both popups are now `PlasmaCore.AppletPopup` with
`margin: 12` (floating). Flyout is as wide as its icons (max 5 per row), 40 px cells.
The `^` arrow flips while the flyout is open.
**Next:** VPN tile, airplane mode, overlay icons. Notifications live in the stock tray, so removing
it would likely lose popups unless the Notifications widget is added to the panel.

**v0.10.0** (confirmed, all tests passed on the real desktop): tiles are in `Tile.qml` (that step looked right on the desktop) and
now draw their own background: accent color when on, split arrow half, theme colors only. Panel,
slider and lists are still Plasma-themed. Plasma's panel is kept on purpose (NoBackground loses
corners/shadow/blur).

**v0.9.1** (confirmed): Wi-Fi list sorted by signal bars, connected network first.

**v0.9.0** (confirmed): Wi-Fi tile (on/off, network list, connect/disconnect). NetworkManagerQt
(`sudo dnf install 'cmake(KF6NetworkManagerQt)'`). New networks: empty profile + access point, so NM picks
the security type and Plasma's agent asks for the password. A new profile that never connects is removed.
No 802.1X/WEP setup, hidden networks, forget or hotspot. Test (needs python3-dbusmock):
`dbus-run-session python3 tests/fake_nm.py` covers listing and on/off only. Desktop: card `wlp6s0`,
Ethernet stays up, NM permissions all yes.

**v0.8.0** (confirmed): Bluetooth tile (on/off, connect/disconnect paired devices; no
pairing). Uses BluezQt (`sudo dnf install 'cmake(KF6BluezQt)'`). On/off sets rfkill AND adapter
power, like Plasma's applet. Test: `dbus-run-session python3 tests/fake_bluez.py`. Desktop: rfkill
is writable; paired devices are two game controllers, which usually connect from their own side.

**v0.7.0** (confirmed, all tests passed on the real desktop): tile grid + Night Light tile. Plasma 6.8.4 only has
`inhibit`/`uninhibit`, so the tile suspends/resumes; it can't force Night Light on. Plasma 6.9
dev code adds `activateManual`/`deactivateManual` (then `enabled=false` no longer means unusable).
`available` is always true, so grey-out uses `enabled`. Test on a `wip` branch, then merge to main. Outputs: Arctis Nova 7P Pro, onboard line out, HDMI monitor.

**v0.6.1**: fixes the panel not shrinking; confirmed on the real desktop, as are volume and the output picker. In a popup window, bind
`Layout.min/max` to your own wanted size, never to the item's `width`/`height`.

**v0.6.0** (all else confirmed on the real desktop): arrow next to the volume slider opens an output
device list; clicking sets the default. Outputs only: no ports, no mic, no moving of pinned streams.
Confirmed on the real desktop.

**v0.5.0** (confirmed): Quick Settings button + panel with the volume slider. Build needs
`sudo dnf install 'cmake(KF6PulseAudioQt)'`.

**v0.4.1** (pushed after 0.4.0): flyout empty-state hint now says "Drag an icon here to hide it".
Light/dark reviewed by reading the code: hover, drop outline, chevron and hint all use Plasma theme
colors, nothing hard-coded. Not yet eyeballed with `plasma-apply-colorscheme BreezeLight` / `BreezeDark`.
Icons that arrive as raw pixmaps (not theme names) keep the app's own colors; can't be recolored.

**v0.4.0**, confirmed on the real desktop (Plasma 6, Wayland): drag to reorder, and drag between the
taskbar and the `^` flyout (drop on `^` hides; drop on the flyout or an icon in it moves it there).
Order is saved in `itemOrder`; closed apps keep their slot. Flyout is a fixed 156 px wide grid
(5 columns) that grows by rows; its size comes from the hidden-icon count, not the contents.
**v0.3.2** (confirmed): third-party icons, tooltips, left/middle click, right-click menus, `^`
overflow, hide/show, sizing fixes.

## Roadmap
**Tray, still to do:** more icon states (attention / overlay icons).
**Quick Settings (next big step):** floating panel, Wi-Fi + network list, Bluetooth + devices, volume,
audio output/input, brightness, battery, airplane mode, Night Light, VPN, power saving, expandable
tiles, custom layout, drag to reorder tiles.
  - Decided: volume via **PulseAudioQt** (talks to Fedora's PipeWire through its Pulse layer; it is
    what KDE's own volume applet uses). Don't go native PipeWire.
  - Plan: build the floating panel shell + ONE working tile (volume slider) first, so window placement
    on Wayland is proven before adding tiles. Popups use `PlasmaCore.AppletPopup` (since v0.16.0).
**Look:** Fluent style, rounded corners, translucency, shadows, animations, light/dark/system themes,
accent colors, opacity, icon size, spacing, compact mode. Use Fluent UI System Icons (open source),
never Microsoft's fonts or icon files.
**Later:** accessibility, performance, multi-monitor.
**Out of scope:** clock, calendar, notifications.
**Keep the stock tray running** until we've checked what breaks without it.

## How we test
I (Claude) usually can't run Plasma. Always say what is untested. Two checks exist:
1. `dbus-run-session python3 tests/fake_tray.py`: C++ model, ordering, closed-app merge (prints PASS).
2. `dbus-run-session xvfb-run -a python3 tests/e2e/drag.py`: real mouse drags on the panel and flyout
   QML with stand-in Plasma modules (X11, Qt 6.4). QuickSettings is stubbed out. It can't prove
   Wayland/Plasma behavior, so the user confirms on the real desktop.
Delivery: Claude hands over a `git apply` patch against the pushed repo; user applies, builds,
tests, commits, pushes.

## Files
- src/tray.h, src/tray.cpp: D-Bus model and menus (needs cmake build + sudo install after edits)
- package/contents/ui/main.qml, TrayIcon.qml: panel row and overflow (upgrade package + restart)
- package/contents/config/main.xml: saved settings
- tests/: `dbus-run-session python3 tests/fake_tray.py` and `tests/volume.sh`, `dbus-run-session python3 tests/fake_kwin.py` (C++ side only)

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
Menus use the Plasma widget style, not Windows 11 yet; lazy submenus may be empty; no Wayland activation token
(a clicked app may not come to the front); horizontal panels only.

## Update the install
    cmake --build build && sudo cmake --install build
    kpackagetool6 --type Plasma/Applet --upgrade package
    systemctl --user restart plasma-plasmashell

**v0.11.0** (confirmed): scroll on app icons sends SNI `Scroll`; wheel over the Quick Settings button
or volume slider changes volume 5% per notch. Attention icons already work; overlay icons still missing.

**v0.12.0** (confirmed): microphone row (mute, level, picker). `VolumeRow.qml` is shared by output
and mic; `Volume` has `input: true` for the mic. Moving a muted mic's level does not unmute it.

**v0.13.0** (confirmed): Power mode tile (click cycles saver/balanced/performance; D-Bus
`org.freedesktop.UPower.PowerProfiles`, which Fedora's tuned-ppd provides). Panel button shows a network
icon beside volume. Test: `tests/fake_power.py`.
VPN tile: deferred, still on the roadmap (user uses a VPN, not on the desktop right now). User plans to
install on a laptop when finished; battery and brightness can be tested there.

**v0.14.0** (confirmed: hidden on desktop, reads the battery on the laptop): battery icon and percent in the panel button, only when UPower reports a
laptop battery.
Test: `tests/fake_upower.py`.

**v0.15.0** (confirmed): one brightness slider per screen, via PowerDevil's
`org.kde.ScreenBrightness` (session bus). Desktop reports `display6` and `display7`. PowerDevil already
debounces DDC/CI writes, so there is no rate limit of our own. Test: `tests/fake_brightness.py`.
