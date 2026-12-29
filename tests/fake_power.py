"""Self-check, run with: dbus-run-session python3 tests/fake_power.py
Fakes the power-profile service on a private bus, so your real power mode is left alone."""
import os, subprocess, sys
import dbus, dbus.service
from dbus.mainloop.glib import DBusGMainLoop
from gi.repository import GLib

DBusGMainLoop(set_as_default=True)
bus = dbus.SessionBus()
NAME = "org.freedesktop.UPower.PowerProfiles"
PROPS = "org.freedesktop.DBus.Properties"

class Power(dbus.service.Object):
    active = "balanced"
    @dbus.service.method(PROPS, in_signature="s", out_signature="a{sv}")
    def GetAll(self, iface):
        profiles = [dbus.Dictionary({"Profile": p}, signature="sv") for p in ("power-saver", "balanced", "performance")]
        return {"ActiveProfile": self.active, "Profiles": dbus.Array(profiles, signature="a{sv}")}
    @dbus.service.method(PROPS, in_signature="ssv")
    def Set(self, iface, prop, value):
        self.active = str(value)
        self.PropertiesChanged(NAME, {"ActiveProfile": self.active}, [])
    @dbus.service.signal(PROPS, signature="sa{sv}as")
    def PropertiesChanged(self, iface, changed, gone): pass

name = dbus.service.BusName(NAME, bus)
power = Power(bus, "/org/freedesktop/UPower/PowerProfiles")
env = dict(os.environ, DBUS_SYSTEM_BUS_ADDRESS=os.environ["DBUS_SESSION_BUS_ADDRESS"])
check = subprocess.Popen([sys.argv[1] if len(sys.argv) > 1 else "build/powercheck"], env=env)
loop = GLib.MainLoop()
GLib.timeout_add(50, lambda: check.poll() is None or loop.quit())
loop.run()
sys.exit(check.returncode)
