// Run through tests/fake_upower.py, which provides the fake battery.
#include "battery.h"
#include <QCoreApplication>
#include <QTest>
#include <cstdio>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    Battery battery;
    auto expect = [&](bool present, int percent, const char *icon) {
        if (!QTest::qWaitFor([&] { return battery.present() == present && battery.percent() == percent
                                       && battery.icon() == icon; }, 3000)) {
            fprintf(stderr, "FAIL: wanted %d %d %s, got %d %d %s\n", present, percent, icon,
                    battery.present(), battery.percent(), qPrintable(battery.icon()));
            exit(1);
        }
    };
    expect(true, 47, "battery-050");
    expect(true, 98, "battery-100-charging"); // the fake changes by itself
    expect(false, 98, "battery-100-charging"); // a UPS is not a laptop battery
    puts("PASS");
}
