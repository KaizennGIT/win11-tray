// Run through tests/fake_brightness.py, which provides two fake screens.
#include "brightness.h"
#include <QCoreApplication>
#include <QTest>
#include <cstdio>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    Brightness brightness;
    auto percent = [&](int i) { return brightness.displays().value(i).toMap().value("percent").toInt(); };
    auto expect = [&](bool ok, const char *what) {
        if (!ok) {
            fprintf(stderr, "FAIL: %s\n", what);
            exit(1);
        }
    };
    expect(brightness.displays().size() == 2, "two screens");
    expect(percent(0) == 50 && percent(1) == 100, "starting levels");
    brightness.setPercent("display7", 30);
    expect(percent(1) == 30 && percent(0) == 50, "only that screen moves");
    brightness.setPercent("display7", 500);
    expect(percent(1) == 100, "clamped");
    // The fake reports 20 on display6 once display7 reaches 0: an outside change.
    brightness.setPercent("display7", -5);
    expect(QTest::qWaitFor([&] { return percent(0) == 20; }, 3000), "outside change seen");
    expect(percent(1) == 0, "clamped low");
    puts("PASS");
}
