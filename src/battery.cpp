#include "battery.h"
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusServiceWatcher>
#include <QVariantMap>

static const QString SERVICE = QStringLiteral("org.freedesktop.UPower");
static const QString PATH = QStringLiteral("/org/freedesktop/UPower/devices/DisplayDevice");
static const QString DEVICE = QStringLiteral("org.freedesktop.UPower.Device");
static const QString PROPS = QStringLiteral("org.freedesktop.DBus.Properties");

Battery::Battery(QObject *parent) : QObject(parent)
{
    auto bus = QDBusConnection::systemBus();
    bus.connect(SERVICE, PATH, PROPS, QStringLiteral("PropertiesChanged"), this, SLOT(refresh()));
    auto watcher = new QDBusServiceWatcher(SERVICE, bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, &Battery::refresh);
    refresh();
}

// shortcut: blocking read with a 1 s cap, like Power mode; go async if the panel ever stutters.
void Battery::refresh()
{
    auto message = QDBusMessage::createMethodCall(SERVICE, PATH, PROPS, QStringLiteral("GetAll"));
    message << DEVICE;
    const QDBusMessage reply = QDBusConnection::systemBus().call(message, QDBus::Block, 1000);
    const QVariantMap values = reply.type() == QDBusMessage::ReplyMessage
        ? qdbus_cast<QVariantMap>(reply.arguments().value(0)) : QVariantMap();

    // Type 2 is a battery; 3 would be a desktop's UPS.
    m_present = values.value(QStringLiteral("IsPresent")).toBool()
        && values.value(QStringLiteral("Type")).toUInt() == 2;
    m_percent = qBound(0, qRound(values.value(QStringLiteral("Percentage")).toDouble()), 100);
    const uint state = values.value(QStringLiteral("State")).toUInt(); // 1 charging, 4 full
    m_icon = QStringLiteral("battery-%1%2").arg((m_percent + 5) / 10 * 10, 3, 10, QLatin1Char('0'))
                 .arg(state == 1 || state == 4 ? QStringLiteral("-charging") : QString());
    Q_EMIT changed();
}
