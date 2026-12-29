"""Self-check, run with: dbus-run-session python3 tests/fake_tray.py
Fakes KDE's watcher and one app icon, then runs the built check program."""
import os, subprocess, sys
import dbus, dbus.service
from dbus.mainloop.glib import DBusGMainLoop
from gi.repository import GLib

DBusGMainLoop(set_as_default=True)
bus = dbus.SessionBus()
ITEM = "org.kde.StatusNotifierItem"
WATCHER = "org.kde.StatusNotifierWatcher"
clicked, events, scrolled = [], [], []

def node(i, props, children=()):
    return dbus.Struct((dbus.Int32(i), dbus.Dictionary(props, signature="sv"),
                        dbus.Array(children, signature="v")), signature="ia{sv}av", variant_level=1)

class Menu(dbus.service.Object):
    @dbus.service.method("com.canonical.dbusmenu", in_signature="i", out_signature="b")
    def AboutToShow(self, i): return False
    @dbus.service.method("com.canonical.dbusmenu", in_signature="iias", out_signature="u(ia{sv}av)")
    def GetLayout(self, parent, depth, names):
        sub = node(3, {"label": "More", "children-display": "submenu"}, [node(4, {"label": "Deep"})])
        return 1, node(0, {}, [node(1, {"label": "_Quit"}), node(2, {"type": "separator"}), sub])
    @dbus.service.method("com.canonical.dbusmenu", in_signature="isvu")
    def Event(self, i, name, data, stamp): events.append((int(i), str(name)))

class Watcher(dbus.service.Object):
    @dbus.service.method(WATCHER, in_signature="s")
    def RegisterStatusNotifierHost(self, name): pass
    @dbus.service.method(dbus.PROPERTIES_IFACE, in_signature="ss", out_signature="v")
    def Get(self, iface, prop):
        me = bus.get_unique_name()
        return dbus.Array([me + "/StatusNotifierItem", me + "/Second"], signature="s")

class Item(dbus.service.Object):
    app_id = "fake"
    @dbus.service.method(dbus.PROPERTIES_IFACE, in_signature="s", out_signature="a{sv}")
    def GetAll(self, iface):
        pixel = dbus.Array([dbus.Byte(255)] * 16, signature="y")
        return {"Title": "Fake app", "Id": self.app_id, "Status": "Active", "IconName": "", "Menu": dbus.ObjectPath("/Menu"),
                "IconPixmap": dbus.Array([(2, 2, pixel)], signature="(iiay)")}
    @dbus.service.method(ITEM, in_signature="ii")
    def Activate(self, x, y): clicked.append((x, y))
    @dbus.service.method(ITEM, in_signature="is")
    def Scroll(self, delta, orientation): scrolled.append((int(delta), str(orientation)))

keep = [dbus.service.BusName(WATCHER, bus), Watcher(bus, "/StatusNotifierWatcher"),
        Item(bus, "/StatusNotifierItem"), Menu(bus, "/Menu")]
second = Item(bus, "/Second")
second.app_id = "second"
here = os.path.dirname(os.path.abspath(__file__))
env = dict(os.environ, QT_QPA_PLATFORM="offscreen")
proc = subprocess.Popen([here + "/../build/traycheck"], env=env)
loop = GLib.MainLoop()
GLib.timeout_add(100, lambda: proc.poll() is None or loop.quit())
GLib.timeout_add_seconds(10, loop.quit)
loop.run()
ok = proc.poll() == 0 and clicked == [(3, 4)] and events == [(1, "clicked")] and scrolled == [(-120, "vertical")]
proc.kill()
print("PASS" if ok else "FAIL")
sys.exit(0 if ok else 1)
