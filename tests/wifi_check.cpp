// Run through tests/fake_nm.py, which provides the fake NetworkManager.
#include "wifi.h"
#include <QCoreApplication>
#include <QTest>
#include <cstdio>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    Wifi wifi;
    auto expect = [](const char *what, auto ok) {
        if (!QTest::qWaitFor(ok, 3000)) {
            fprintf(stderr, "FAIL: %s\n", what);
            exit(1);
        }
    };
    expect("starts on", [&] { return wifi.state() == "on"; });
    expect("panel shows disconnected", [&] { return wifi.icon() == "network-wireless-disconnected"; });
    expect("lists both networks", [&] { return wifi.networks().size() == 2; });
    expect("strongest first", [&] { return wifi.networks().value(0).toMap()["ssid"] == "Home"; });
    wifi.toggle();
    expect("turns off and empties", [&] { return wifi.state() == "off" && wifi.networks().isEmpty(); });
    wifi.toggle();
    expect("turns on", [&] { return wifi.state() == "on" && wifi.networks().size() == 2; });
    puts("PASS");
}
