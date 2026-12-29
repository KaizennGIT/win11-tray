"""Self-check, run with: dbus-run-session python3 tests/fake_brightness.py
Fakes two screens on a private bus, so your real brightness is left alone."""
import subprocess, sys
import dbus, dbus.service
from dbus.mainloop.glib import DBusGMainLoop
from gi.repository import GLib

DBusGMainLoop(set_as_default=True)
bus = dbus.SessionBus()
NAME = "org.kde.ScreenBrightness"
ROOT = "/org/kde/ScreenBrightness"
PROPS = "org.freedesktop.DBus.Properties"

class Root(dbus.service.Object):
    @dbus.service.method(PROPS, in_signature="s", out_signature="a{sv}")
    def GetAll(self, iface):
        return {"DisplaysDBusNames": dbus.Array(["display6", "display7"], signature="s")}
    @dbus.service.signal(NAME, signature="siss")
    def BrightnessChanged(self, name, value, client, context): pass

class Display(dbus.service.Object):
    def __init__(self, name, value, top):
        super().__init__(bus, ROOT + "/" + name)
        self.name, self.value, self.top = name, value, top
    @dbus.service.method(PROPS, in_signature="s", out_signature="a{sv}")
    def GetAll(self, iface):
        return {"Label": "Fake " + self.name, "Brightness": dbus.Int32(self.value),
                "MaxBrightness": dbus.Int32(self.top)}
    @dbus.service.method(NAME + ".Display", in_signature="iu")
    def SetBrightness(self, value, flags):
        self.value = int(value)
        root.BrightnessChanged(self.name, self.value, "", "")
        if self.value == 0:
            root.BrightnessChanged("display6", 2000, "", "")

busname = dbus.service.BusName(NAME, bus)
root = Root(bus, ROOT)
screens = [Display("display6", 5000, 10000), Display("display7", 100, 100)]
check = subprocess.Popen([sys.argv[1] if len(sys.argv) > 1 else "build/brightnesscheck"])
loop = GLib.MainLoop()
GLib.timeout_add(50, lambda: check.poll() is None or loop.quit())
loop.run()
sys.exit(check.returncode)
