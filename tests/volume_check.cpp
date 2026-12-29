// Drives Volume against a real PulseAudio server and checks the result with pactl.
#include "volume.h"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QProcess>
#include <cstdio>
#include <functional>

static QString run(const QString &command)
{
    QProcess p;
    p.start("sh", {"-c", command});
    p.waitForFinished();
    return QString::fromUtf8(p.readAllStandardOutput());
}

static void check(const char *what, const std::function<bool()> &ok)
{
    QElapsedTimer t;
    t.start();
    while (!ok() && t.elapsed() < 15000)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
    printf("%s %s\n", ok() ? "PASS" : "FAIL", what);
    if (!ok())
        exit(1);
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    Volume v;
    check("finds default sink", [&] { return v.available() && v.device() == "First"; });
    run("pactl set-sink-volume first 80% 40%");
    check("sees outside change", [&] { return v.percent() == 80; });
    v.setPercent(40);
    check("sets volume", [&] { return v.percent() == 40; });
    check("keeps left/right balance", [] { const QString s = run("pactl get-sink-volume first"); return s.contains("40%") && s.contains("20%"); });
    v.setMuted(true);
    check("mutes", [&] { return v.muted() && run("pactl get-sink-mute first").contains("yes"); });
    v.setPercent(50);
    check("slider unmutes", [&] { return !v.muted() && v.percent() == 50; });
    check("lists outputs", [&] { return v.devices().size() == 2; });
    v.setDevice("second");
    check("switches output", [&] { return v.device() == "Second" && run("pactl get-default-sink").trimmed() == "second"; });
    v.setDevice("gone");
    check("ignores a missing device", [&] { return v.device() == "Second"; });
    run("pactl set-default-sink first");
    check("follows default switch", [&] { return v.device() == "First"; });
    run("pactl set-default-sink second");
    check("follows it back", [&] { return v.device() == "Second"; });
    run("pactl unload-module $(pactl list short modules | grep sink_name=second | cut -f1)");
    check("survives device removal", [&] { return v.device() == "First" && v.devices().size() == 1; });
    v.setPercent(50);
    check("half for wheel", [&] { return v.percent() == 50; });
    v.wheel(120);
    check("one notch is 5%", [&] { return v.percent() == 55; });
    v.wheel(-60);
    v.wheel(-60);
    check("small touchpad steps add up", [&] { return v.percent() == 50; });
    Volume mic;
    mic.setInput(true);
    check("finds mic, skips monitors", [&] { return mic.device() == "Mic1" && mic.devices().size() == 2; });
    mic.setMuted(true);
    check("mutes mic", [&] { return mic.muted(); });
    mic.setPercent(40);
    check("mic stays muted on slider", [&] { return mic.percent() == 40 && mic.muted(); });
    mic.setDevice("mic2");
    check("switches mic", [&] { return mic.device() == "Mic2" && run("pactl get-default-source").trimmed() == "mic2"; });
    run("pactl unload-module $(pactl list short modules | grep source_name=mic2 | cut -f1)");
    check("survives mic removal", [&] { return mic.device() != "Mic2" && mic.devices().size() == 1; });
    run("pulseaudio -k; sleep 1; sh \"$START_PULSE\"");
    check("notices server restart", [&] { return v.available() && v.percent() == 100; });
    run("pactl set-sink-volume first 30%");
    check("still live after restart", [&] { return v.percent() == 30; });
}
