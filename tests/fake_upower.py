"""Self-check, run with: dbus-run-session python3 tests/fake_upower.py
Fakes UPower's battery on a private bus."""
import os, subprocess, sys
import dbus, dbus.service
from dbus.mainloop.glib import DBusGMainLoop
from gi.repository import GLib

DBusGMainLoop(set_as_default=True)
bus = dbus.SessionBus()
DEVICE = "org.freedesktop.UPower.Device"
PROPS = "org.freedesktop.DBus.Properties"

class Battery(dbus.service.Object):
    values = {"IsPresent": True, "Type": dbus.UInt32(2), "Percentage": 47.4, "State": dbus.UInt32(2)}
    @dbus.service.method(PROPS, in_signature="s", out_signature="a{sv}")
    def GetAll(self, iface): return self.values
    @dbus.service.signal(PROPS, signature="sa{sv}as")
    def PropertiesChanged(self, iface, changed, gone): pass
    def update(self, **changes):
        self.values.update(changes)
        self.PropertiesChanged(DEVICE, changes, [])

name = dbus.service.BusName("org.freedesktop.UPower", bus)
battery = Battery(bus, "/org/freedesktop/UPower/devices/DisplayDevice")
GLib.timeout_add(1000, lambda: battery.update(Percentage=97.6, State=dbus.UInt32(1)))
GLib.timeout_add(2000, lambda: battery.update(Type=dbus.UInt32(3)))
env = dict(os.environ, DBUS_SYSTEM_BUS_ADDRESS=os.environ["DBUS_SESSION_BUS_ADDRESS"])
check = subprocess.Popen([sys.argv[1] if len(sys.argv) > 1 else "build/batterycheck"], env=env)
loop = GLib.MainLoop()
GLib.timeout_add(50, lambda: check.poll() is None or loop.quit())
loop.run()
sys.exit(check.returncode)
