"""Real mouse drags against package/contents/ui with stand-in Plasma modules (X11 only).
Run:  dbus-run-session xvfb-run -a python3 tests/e2e/drag.py
It does NOT prove Wayland or real Plasma behavior."""
import json, os, pathlib, shutil, subprocess, sys, tempfile, threading, time
import dbus, dbus.service
from dbus.mainloop.glib import DBusGMainLoop
from gi.repository import GLib

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent.parent
WATCHER, ITEM = "org.kde.StatusNotifierWatcher", "org.kde.StatusNotifierItem"
APPS = "abcdefg"

DBusGMainLoop(set_as_default=True)
bus = dbus.SessionBus()

class Watcher(dbus.service.Object):
    @dbus.service.method(WATCHER, in_signature="s")
    def RegisterStatusNotifierHost(self, name): pass
    @dbus.service.method(dbus.PROPERTIES_IFACE, in_signature="ss", out_signature="v")
    def Get(self, iface, prop):
        return dbus.Array([bus.get_unique_name() + "/" + a for a in APPS], signature="s")
    @dbus.service.signal(WATCHER, signature="s")
    def StatusNotifierItemUnregistered(self, item): pass

class Item(dbus.service.Object):
    def __init__(self, app):
        super().__init__(bus, "/" + app)
        self.app = app
    @dbus.service.method(dbus.PROPERTIES_IFACE, in_signature="s", out_signature="a{sv}")
    def GetAll(self, iface):
        return {"Id": self.app, "Title": self.app, "Status": "Active", "IconName": "x"}

keep = [dbus.service.BusName(WATCHER, bus)] + [Item(a) for a in APPS]
watcher = Watcher(bus, "/StatusNotifierWatcher")

tmp = pathlib.Path(tempfile.mkdtemp())
build = tmp / "build"
subprocess.run(["cmake", "-S", HERE, "-B", build], check=True, stdout=subprocess.DEVNULL)
subprocess.run(["cmake", "--build", build, "-j4"], check=True, stdout=subprocess.DEVNULL)
ui = tmp / "ui"
shutil.copytree(ROOT / "package/contents/ui", ui)
shutil.copy(HERE / "Harness.qml", ui)
(ui / "QuickSettings.qml").write_text("import QtQuick\nItem {}\n")  # needs KDE libraries

runner = shutil.which("qmlscene") or "/usr/lib/qt6/bin/qmlscene"
if not os.path.exists(runner):
    runner = "/usr/lib64/qt6/bin/qmlscene"
env = dict(os.environ, QT_QPA_PLATFORM="xcb", QT_QUICK_BACKEND="software")
app = subprocess.Popen([runner, "-I", str(HERE / "stubs"), "-I", str(build / "qml"), str(ui / "Harness.qml")],
                       env=env, stderr=subprocess.PIPE, text=True)
state, log = {}, []

def read():
    for line in app.stderr:
        if "STATE " in line:
            state.update({"popup": None})
            state.update(json.loads(line.split("STATE ", 1)[1]))
        else:
            log.append(line.rstrip())

def settle():
    time.sleep(0.45)

def mouse(*args):
    subprocess.run(["xdotool", *map(str, args)], check=True)

def point(app_id, side):
    b = state["icons"][app_id]
    return b["x"] + b["w"] * {"left": 0.25, "right": 0.75}[side], b["y"] + b["h"] / 2

def chevron():
    b = state["chevron"]
    return b["x"] + b["w"] / 2, b["y"] + b["h"] / 2

def move(x, y):
    mouse("mousemove", int(x), int(y))
    time.sleep(0.05)

def press(app_id):
    b = state["icons"][app_id]
    x, y = b["x"] + b["w"] / 2, b["y"] + b["h"] / 2
    move(x, y)
    time.sleep(0.2)
    mouse("mousedown", 1)
    time.sleep(0.2)
    for step in (6, 12, 20):
        move(x, y - step)

def hover(x, y):
    move(x, y - 3)
    move(x, y)
    settle()

def release():
    mouse("mouseup", 1)
    settle()

def drag(app_id, x, y):
    press(app_id)
    hover(x, y)
    release()

def row(flyout):
    boxes = [(b["y"], b["x"], a) for a, b in state["icons"].items() if b["flyout"] == flyout]
    return "".join(a for _, _, a in sorted(boxes))

def badges():
    return ["unpin" if b["unpin"] else "pin" for b in state["badges"]]

def inside(box):
    return all(box["x"] <= b["x"] and b["x"] + b["w"] <= box["x"] + box["w"] for b in state["badges"])

failed = []
def check(name, got, want):
    print(("ok   " if got == want else "FAIL ") + name + ("" if got == want else f": got {got!r}, want {want!r}"))
    if got != want:
        failed.append(name)

def scenarios():
    time.sleep(2)
    check("start", row(False), APPS)

    press("a"); hover(*point("c", "right"))
    check("icons stay put mid-drag", row(False), APPS)
    c = state["icons"]["c"]
    check("line after c", [l["x"] for l in state["lines"]], [c["x"] + c["w"]])
    check("same area, no badge", badges(), [])
    release()
    check("drop after c", row(False), "bcadefg")
    check("line gone", state["lines"], [])

    drag("e", *point("b", "left"))
    check("drop before first", row(False), "ebcadfg")

    press("a"); hover(*point("e", "left"))
    hover(700, 600)
    release()
    check("cancel changes nothing", row(False), "ebcadfg")

    press("d")
    e = state["icons"]["e"]
    hover(e["x"] + e["w"] + 1, e["y"] + e["h"] / 2)
    check("line shows in the gap", len(state["lines"]), 1)
    release()
    check("drop in the gap", row(False), "edbcafg")

    press("a"); hover(*chevron())
    check("panel icon on ^: unpin badge", badges(), ["unpin"])
    release()
    check("drop on ^ hides", (row(False), row(True)), ("edbcfg", "a"))
    drag("e", *chevron())
    check("second hide keeps old slots", (row(False), row(True)), ("dbcfg", "ea"))

    press("e"); hover(*chevron())
    check("flyout icon on ^: pin badge", badges(), ["pin"])
    release()
    check("drop on ^ pins, old slot", (row(False), row(True)), ("edbcfg", "a"))
    drag("e", *chevron())
    press("d"); hover(*point("a", "left"))
    check("panel to flyout: unpin badge", badges(), ["unpin"])
    check("badge stays inside the cell", inside(state["icons"]["a"]), True)
    release()
    check("panel to flyout", (row(False), row(True)), ("bcfg", "eda"))
    drag("a", *point("e", "left"))
    check("reorder in flyout", row(True), "aed")
    press("d"); hover(*point("b", "right"))
    check("flyout to panel: pin badge", badges(), ["pin"])
    check("badge stays inside the cell", inside(state["icons"]["b"]), True)
    release()
    check("flyout to panel", (row(False), row(True)), ("bdcfg", "ae"))

    press("b"); p = state["popup"]
    hover(p["x"] + 1, p["y"] + 20)
    check("line in empty space", len(state["lines"]), 1)
    check("empty space: unpin badge", badges(), ["unpin"])
    release()
    check("empty space goes to end", (row(False), row(True)), ("dcfg", "aeb"))

    for app_id in "dcf":
        drag(app_id, *point("b", "right"))
    check("six hidden, two rows", row(True), "aebfcd")
    press("a"); p = state["popup"]
    hover(p["x"] + 150, p["y"] + 56)
    last = state["icons"]["d"]
    check("flyout icon in empty space: no badge", badges(), [])
    check("line after last on row 2", [(l["x"], l["y"]) for l in state["lines"]], [(last["x"] + last["w"], last["y"] + 7)])
    release()
    check("empty cell goes to end", row(True), "ebfcda")

    press("g"); hover(*point("e", "left"))
    GLib.idle_add(lambda: watcher.StatusNotifierItemUnregistered(bus.get_unique_name() + "/g"))
    settle()
    release()
    check("app quits mid-drag, no crash", (app.poll(), row(False), row(True)), (None, "", "ebfcda"))
    check("order saved", "".join(a for a in state["saved"] if a != "g"), "ebfcda")

    press("e"); hover(*chevron())
    check("empty panel, flyout icon on ^: pin badge still shows", badges(), ["pin"])
    release()
    check("drop on ^ brings it back", row(False), "e")
    check("badge gone", state["badges"], [])

def run():
    try:
        scenarios()
    except Exception as error:
        failed.append(repr(error))
        print("ERROR", repr(error))
    finally:
        loop.quit()

loop = GLib.MainLoop()
threading.Thread(target=read, daemon=True).start()
threading.Thread(target=run, daemon=True).start()
loop.run()
app.kill()
shutil.rmtree(tmp)
if failed:
    print("\n".join(log[-20:]))
print("FAIL" if failed else "PASS")
sys.exit(bool(failed))
