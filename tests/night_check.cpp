// Run through tests/fake_kwin.py, which provides the fake KWin.
#include "nightlight.h"
#include <QCoreApplication>
#include <QTest>
#include <cstdio>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    auto expect = [](NightLight &night, const char *want) {
        if (!QTest::qWaitFor([&] { return night.state() == QLatin1String(want); }, 2000)) {
            fprintf(stderr, "FAIL: wanted %s, got %s\n", want, qPrintable(night.state()));
            exit(1);
        }
    };
    {
        NightLight night;
        expect(night, "waiting");
        night.toggle();
        expect(night, "suspended");
        night.toggle();
        expect(night, "waiting");
        night.toggle(); // destroyed while suspending: must release
        expect(night, "suspended");
    }
    NightLight after;
    expect(after, "waiting");
    puts("PASS");
}
