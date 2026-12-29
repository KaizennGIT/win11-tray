// Run through tests/fake_power.py, which provides the fake power-profile service.
#include "powermode.h"
#include <QCoreApplication>
#include <QTest>
#include <cstdio>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    PowerMode power;
    auto expect = [&](const char *want) {
        if (!QTest::qWaitFor([&] { return power.profile() == want; }, 3000)) {
            fprintf(stderr, "FAIL: wanted %s, got %s\n", want, qPrintable(power.profile()));
            exit(1);
        }
    };
    expect("balanced");
    power.next();
    expect("performance");
    power.next();
    expect("power-saver");
    power.next();
    expect("balanced");
    puts("PASS");
}
