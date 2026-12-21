"""Self-check, run with: dbus-run-session python3 tests/fake_tray.py
Fakes KDE's watcher and one app icon, then runs check.qml against the built plugin."""
import os, shutil, subprocess, sys
import dbus, dbus.service
from dbus.mainloop.glib import DBusGMainLoop
from gi.repository import GLib

DBusGMainLoop(set_as_default=True)
bus = dbus.SessionBus()
ITEM = "org.kde.StatusNotifierItem"
WATCHER = "org.kde.StatusNotifierWatcher"
clicked = []

class Watcher(dbus.service.Object):
    @dbus.service.method(WATCHER, in_signature="s")
    def RegisterStatusNotifierHost(self, name): pass
    @dbus.service.method(dbus.PROPERTIES_IFACE, in_signature="ss", out_signature="v")
    def Get(self, iface, prop):
        return dbus.Array([bus.get_unique_name() + "/StatusNotifierItem"], signature="s")

class Item(dbus.service.Object):
    @dbus.service.method(dbus.PROPERTIES_IFACE, in_signature="s", out_signature="a{sv}")
    def GetAll(self, iface):
        pixel = dbus.Array([dbus.Byte(255)] * 16, signature="y")
        return {"Title": "Fake app", "Status": "Active", "IconName": "",
                "IconPixmap": dbus.Array([(2, 2, pixel)], signature="(iiay)")}
    @dbus.service.method(ITEM, in_signature="ii")
    def Activate(self, x, y): clicked.append((x, y))

keep = [dbus.service.BusName(WATCHER, bus), Watcher(bus, "/StatusNotifierWatcher"),
        Item(bus, "/StatusNotifierItem")]
qml = shutil.which("qml-qt6") or shutil.which("qml6") or "/usr/lib/qt6/bin/qml"
here = os.path.dirname(os.path.abspath(__file__))
env = dict(os.environ, QT_QPA_PLATFORM="offscreen")
proc = subprocess.Popen([qml, "-I", here + "/../build/qml", here + "/check.qml"], env=env)
loop = GLib.MainLoop()
GLib.timeout_add(100, lambda: proc.poll() is None or loop.quit())
GLib.timeout_add_seconds(10, loop.quit)
loop.run()
ok = proc.poll() == 0 and clicked == [(3, 4)]
proc.kill()
print("PASS" if ok else "FAIL")
sys.exit(0 if ok else 1)
