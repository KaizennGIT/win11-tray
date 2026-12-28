"""Self-check, run with: dbus-run-session python3 tests/fake_bluez.py
Fakes BlueZ on a private bus posing as the system bus, then runs the built check program.
On/off is only tested where there is no /dev/rfkill, so your real radio is left alone."""
import os, subprocess, sys
import dbus, dbus.service
from dbus.mainloop.glib import DBusGMainLoop
from gi.repository import GLib

DBusGMainLoop(set_as_default=True)
bus = dbus.SessionBus()
PROPS = "org.freedesktop.DBus.Properties"
ADAPTER, DEVICE = "org.bluez.Adapter1", "org.bluez.Device1"
objects = {}

class Failed(dbus.DBusException):
    _dbus_error_name = "org.bluez.Error.Failed"

class Object(dbus.service.Object):
    def __init__(self, path, iface, props):
        super().__init__(bus, path)
        self.iface, self.props = iface, props
        objects[dbus.ObjectPath(path)] = self
    def change(self, key, value):
        self.props[key] = value
        self.PropertiesChanged(self.iface, {key: value}, [])
    @dbus.service.signal(PROPS, signature="sa{sv}as")
    def PropertiesChanged(self, iface, changed, gone): pass
    @dbus.service.method(PROPS, in_signature="ssv")
    def Set(self, iface, key, value): self.change(key, value)

class Device(Object):
    @dbus.service.method(DEVICE, async_callbacks=("ok", "fail"))
    def Connect(self, ok, fail):
        def done():
            if self.props["Name"] == "Asleep Pad":
                fail(Failed("br-connection-create-socket"))
            else:
                self.change("Connected", True)
                ok()
        GLib.timeout_add(300, done)
    @dbus.service.method(DEVICE)
    def Disconnect(self): self.change("Connected", False)

class Root(dbus.service.Object):
    @dbus.service.method("org.freedesktop.DBus.ObjectManager", out_signature="a{oa{sa{sv}}}")
    def GetManagedObjects(self):
        return {path: {o.iface: o.props} for path, o in objects.items()}

name = dbus.service.BusName("org.bluez", bus)
root = Root(bus, "/")
Object("/org/bluez/hci0", ADAPTER, {"Address": "00:00:00:00:00:00", "Name": "pc", "Alias": "pc", "Powered": True})
for i, (label, paired) in enumerate([("Good Pad", True), ("Asleep Pad", True), ("Stranger", False)]):
    Device(f"/org/bluez/hci0/dev_{i}", DEVICE, {"Address": f"11:11:11:11:11:0{i}", "Name": label, "Alias": label,
           "Icon": "input-gaming", "Paired": paired, "Connected": False,
           "Adapter": dbus.ObjectPath("/org/bluez/hci0")})

env = dict(os.environ, DBUS_SYSTEM_BUS_ADDRESS=os.environ["DBUS_SESSION_BUS_ADDRESS"])
check = subprocess.Popen([sys.argv[1] if len(sys.argv) > 1 else "build/btcheck"], env=env)
loop = GLib.MainLoop()
GLib.timeout_add(50, lambda: check.poll() is None or loop.quit())
loop.run()
sys.exit(check.returncode)
