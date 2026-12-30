# Install win11-tray on the laptop (Fedora KDE, Plasma 6)

Run these in order. If a command fails, stop and copy the **first** error (not the last one).

## 0. Check the laptop

```bash
grep PRETTY_NAME /etc/os-release
plasmashell --version
echo $XDG_SESSION_TYPE
command -v rpm-ostree
```

You want: Fedora, `plasmashell 6.x`, `wayland`, and **nothing** from the last line.
If `rpm-ostree` prints a path (Kinoite / atomic Fedora), stop. These steps won't work there.

## 1. Update first, then reboot

The plugin is compiled against the Qt/KDE headers you install. If those are newer than the
Plasma that's running, the widget can fail to load.

```bash
sudo dnf upgrade --refresh
```

If you use the NVIDIA driver and the kernel or driver updated, wait about 5 minutes (the
module builds in the background). This should print a version number:

```bash
modinfo -F version nvidia
```

Then `reboot`.

## 2. Build dependencies

```bash
sudo dnf install git cmake make gcc-c++ \
  qt6-qtbase-devel qt6-qtdeclarative-devel \
  'cmake(KF6PulseAudioQt)' 'cmake(KF6BluezQt)' 'cmake(KF6NetworkManagerQt)'
```

## 3. Runtime services (should already be there)

```bash
rpm -q plasma-workspace powerdevil NetworkManager bluez pipewire-pulseaudio upower tuned-ppd
```

| Package | What the widget uses it for |
|---|---|
| plasma-workspace | Panel, tray icons, Night Light |
| powerdevil | Brightness sliders |
| NetworkManager | Wi-Fi tile |
| bluez | Bluetooth tile |
| pipewire-pulseaudio | Volume and mic |
| upower | Battery |
| tuned-ppd | Power mode tile |

If only `tuned-ppd` is missing, run `rpm -q power-profiles-daemon`. It does the same job, so
keep it and don't install both.

**Do not install `pulseaudio`.** Only the volume self-test uses it, and it clashes with
PipeWire. Never accept `--allowerasing` for it.

## 4. Build and install (first time)

```bash
git clone https://github.com/KaizennGIT/win11-tray ~/win11-tray
cd ~/win11-tray
cmake -B build
cmake --build build -j$(nproc)
sudo cmake --install build
kpackagetool6 --type Plasma/Applet --install package
systemctl --user restart plasma-plasmashell
```

Already cloned? Run `cd ~/win11-tray && git pull` instead of the first two lines.

## 5. Add it to the panel

Right-click the panel > **Add or Manage Widgets** (wording varies by version) > search
**Windows 11 Tray** > drag it onto a horizontal panel. Keep the stock tray for now.

## 6. Test

Battery:
- [ ] Icon and percent show in the Quick Settings button
- [ ] Percent matches `upower -i /org/freedesktop/UPower/devices/DisplayDevice`
- [ ] Unplug and replug: the icon changes. (With an 80% charge limit on, a plugged-in
      battery that has stopped charging may show the non-charging icon.)

Brightness:
- [ ] A slider for the laptop screen, and dragging it works
- [ ] Brightness keys move the slider while the panel is open
- [ ] At 0% the screen is dim but still readable (brightness keys bring it back if not)
- [ ] External monitor, if you have one: plug in, second slider appears; unplug, it goes

Wi-Fi (v0.9.1):
- [ ] Connected network is first, then strongest to weakest
- [ ] Wi-Fi off and on again
- [ ] Connect to a network it has never seen (your phone's hotspot works)

Quick check of the rest:
- [ ] Bluetooth, volume, mic, Power mode, Night Light

## Updating later

```bash
cd ~/win11-tray && git pull
cmake --build build && sudo cmake --install build
kpackagetool6 --type Plasma/Applet --upgrade package
systemctl --user restart plasma-plasmashell
```

After a big Qt or Plasma update, if the widget breaks, rebuild from clean:
`rm -rf build`, then `cmake -B build`, then the update commands.

## Uninstall

Remove the widget from the panel first.

```bash
kpackagetool6 --type Plasma/Applet --remove io.github.kaizenngit.win11tray
sudo rm -rf /usr/lib64/qt6/qml/io/github/kaizenngit/tray
systemctl --user restart plasma-plasmashell
```
