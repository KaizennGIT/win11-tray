"""Self-check, run with: dbus-run-session python3 tests/fake_kwin.py
Fakes KWin's Night Light, then runs the built check program."""
import subprocess, sys
import dbus, dbus.service
from dbus.mainloop.glib import DBusGMainLoop
from gi.repository import GLib

DBusGMainLoop(set_as_default=True)
bus = dbus.SessionBus()
NAME = "org.kde.KWin.NightLight"
PROPS = "org.freedesktop.DBus.Properties"

class Night(dbus.service.Object):
    cookies, last = set(), 0
    def values(self):
        return {"enabled": True, "inhibited": bool(self.cookies), "targetTemperature": dbus.UInt32(6500)}
    @dbus.service.method(PROPS, in_signature="s", out_signature="a{sv}")
    def GetAll(self, iface): return self.values()
    @dbus.service.signal(PROPS, signature="sa{sv}as")
    def PropertiesChanged(self, iface, changed, gone): pass
    @dbus.service.method(NAME, out_signature="u")
    def inhibit(self):
        self.last += 1
        self.cookies.add(self.last)
        self.PropertiesChanged(NAME, self.values(), [])
        return self.last
    @dbus.service.method(NAME, in_signature="u")
    def uninhibit(self, cookie):
        self.cookies.discard(int(cookie))
        self.PropertiesChanged(NAME, self.values(), [])

name = dbus.service.BusName(NAME, bus)
night = Night(bus, "/org/kde/KWin/NightLight")
check = subprocess.Popen([sys.argv[1] if len(sys.argv) > 1 else "build/nightcheck"])
loop = GLib.MainLoop()
GLib.timeout_add(50, lambda: check.poll() is None or loop.quit())
loop.run()
sys.exit(check.returncode)
