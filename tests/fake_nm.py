"""Self-check, run with: dbus-run-session python3 tests/fake_nm.py
Needs python3-dbusmock. Poses a fake NetworkManager on a private bus, so your real Wi-Fi is left alone.
Covers listing and on/off only, not connecting."""
import os, subprocess, sys
import dbus, dbusmock

env = dict(os.environ, DBUS_SYSTEM_BUS_ADDRESS=os.environ["DBUS_SESSION_BUS_ADDRESS"])
os.environ.update(env)
server, obj = dbusmock.DBusTestCase.spawn_server_template("networkmanager", {}, stdout=subprocess.DEVNULL)
try:
    mock = dbus.Interface(obj, dbusmock.MOCK_IFACE)
    dev = mock.AddWiFiDevice("wlan0", "wlan0", 30)
    mock.AddAccessPoint(dev, "a1", "Home", "11:22:33:44:55:01", 2, 2412, 54000, 80, 0x100)
    mock.AddAccessPoint(dev, "a2", "Cafe", "11:22:33:44:55:02", 2, 2412, 54000, 40, 0)
    code = subprocess.run([sys.argv[1] if len(sys.argv) > 1 else "build/wificheck"], env=env, timeout=20).returncode
finally:
    server.terminate()
sys.exit(code)
