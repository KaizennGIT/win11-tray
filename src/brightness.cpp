#include "brightness.h"
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusServiceWatcher>

static const QString SERVICE = QStringLiteral("org.kde.ScreenBrightness");
static const QString PATH = QStringLiteral("/org/kde/ScreenBrightness");
static const QString DISPLAY = QStringLiteral("org.kde.ScreenBrightness.Display");

static QVariantMap readAll(const QString &path, const QString &interface)
{
    auto message = QDBusMessage::createMethodCall(SERVICE, path,
        QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("GetAll"));
    message << interface;
    const QDBusMessage reply = QDBusConnection::sessionBus().call(message, QDBus::Block, 1000);
    return reply.type() == QDBusMessage::ReplyMessage
        ? qdbus_cast<QVariantMap>(reply.arguments().value(0)) : QVariantMap();
}

Brightness::Brightness(QObject *parent) : QObject(parent)
{
    auto bus = QDBusConnection::sessionBus();
    for (const char *signal : {"DisplayAdded", "DisplayRemoved", "BrightnessRangeChanged"})
        bus.connect(SERVICE, PATH, SERVICE, QLatin1String(signal), this, SLOT(refresh()));
    bus.connect(SERVICE, PATH, SERVICE, QStringLiteral("BrightnessChanged"), this, SLOT(onBrightness(QString,int)));
    auto watcher = new QDBusServiceWatcher(SERVICE, bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, &Brightness::refresh);
    refresh();
}

// shortcut: blocking reads with a 1 s cap, like Power mode; go async if the panel ever stutters.
void Brightness::refresh()
{
    QVariantList found;
    const auto names = readAll(PATH, SERVICE).value(QStringLiteral("DisplaysDBusNames")).toStringList();
    for (const QString &name : names) {
        const QVariantMap values = readAll(PATH + QLatin1Char('/') + name, DISPLAY);
        const int max = values.value(QStringLiteral("MaxBrightness")).toInt();
        if (max <= 0)
            continue;
        found << QVariantMap{{QStringLiteral("name"), name},
                             {QStringLiteral("label"), values.value(QStringLiteral("Label"))},
                             {QStringLiteral("max"), max},
                             {QStringLiteral("percent"), qRound(values.value(QStringLiteral("Brightness")).toInt() * 100.0 / max)}};
    }
    m_displays = found;
    Q_EMIT changed();
}

void Brightness::store(int index, int percent)
{
    QVariantMap display = m_displays.at(index).toMap();
    display[QStringLiteral("percent")] = percent;
    m_displays[index] = display;
    Q_EMIT changed();
}

void Brightness::onBrightness(const QString &name, int value)
{
    for (int i = 0; i < m_displays.size(); ++i) {
        const QVariantMap display = m_displays.at(i).toMap();
        if (display.value(QStringLiteral("name")) == name)
            store(i, qRound(value * 100.0 / display.value(QStringLiteral("max")).toInt()));
    }
}

void Brightness::setPercent(const QString &name, int percent)
{
    percent = qBound(0, percent, 100); // 0 is the dimmest still-visible level, not black
    for (int i = 0; i < m_displays.size(); ++i) {
        const QVariantMap display = m_displays.at(i).toMap();
        if (display.value(QStringLiteral("name")) != name)
            continue;
        auto message = QDBusMessage::createMethodCall(SERVICE, PATH + QLatin1Char('/') + name,
            DISPLAY, QStringLiteral("SetBrightness"));
        message << qRound(display.value(QStringLiteral("max")).toInt() * percent / 100.0)
                << uint(1); // no on-screen popup while dragging
        QDBusConnection::sessionBus().asyncCall(message);
        store(i, percent); // so repeated scroll steps add up before the reply arrives
    }
}
