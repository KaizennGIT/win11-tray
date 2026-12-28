// Run through tests/fake_bluez.py, which provides the fake BlueZ.
#include "bluetooth.h"
#include <QCoreApplication>
#include <QFile>
#include <QTest>
#include <cstdio>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    Bluetooth bt;
    auto row = [&](int i) { return bt.devices().value(i).toMap(); };
    auto expect = [](const char *what, auto ok) {
        if (!QTest::qWaitFor(ok, 3000)) {
            fprintf(stderr, "FAIL: %s\n", what);
            exit(1);
        }
    };
    expect("starts on", [&] { return bt.state() == "on"; });
    expect("only the two paired devices, by name", [&] {
        return bt.devices().size() == 2 && row(0)["name"] == "Asleep Pad" && row(1)["name"] == "Good Pad";
    });
    const QString asleep = row(0)["address"].toString(), good = row(1)["address"].toString();

    bt.toggleDevice(good);
    expect("shows connecting", [&] { return row(1)["busy"] == "Connecting…"; });
    bt.toggleDevice(good); // ignored while busy
    expect("connects", [&] { return row(1)["connected"].toBool() && row(1)["busy"].toString().isEmpty(); });
    bt.toggleDevice(good);
    expect("disconnects", [&] { return !row(1)["connected"].toBool() && row(1)["busy"].toString().isEmpty(); });

    bt.toggleDevice(asleep);
    expect("failed connect is reported", [&] { return !row(0)["error"].toString().isEmpty() && row(0)["busy"].toString().isEmpty(); });
    bt.clearErrors();
    expect("error cleared", [&] { return row(0)["error"].toString().isEmpty(); });

    // toggle() writes rfkill: never do that to a real radio from a test.
    if (QFile::exists("/dev/rfkill")) {
        puts("PASS (on/off skipped: real rfkill present)");
        return 0;
    }
    bt.toggle();
    expect("turns off", [&] { return bt.state() == "off"; });
    bt.toggle();
    expect("turns on", [&] { return bt.state() == "on"; });
    puts("PASS");
}
