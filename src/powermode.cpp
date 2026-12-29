#include "powermode.h"
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusServiceWatcher>
#include <QDBusVariant>
#include <QVariantMap>

static const QString SERVICE = QStringLiteral("org.freedesktop.UPower.PowerProfiles");
static const QString PATH = QStringLiteral("/org/freedesktop/UPower/PowerProfiles");
static const QString PROPS = QStringLiteral("org.freedesktop.DBus.Properties");

PowerMode::PowerMode(QObject *parent) : QObject(parent)
{
    auto bus = QDBusConnection::systemBus();
    bus.connect(SERVICE, PATH, PROPS, QStringLiteral("PropertiesChanged"), this, SLOT(refresh()));
    auto watcher = new QDBusServiceWatcher(SERVICE, bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, &PowerMode::refresh);
    refresh();
}

// shortcut: blocking read with a 1 s cap, like Night Light; go async if the panel ever stutters.
void PowerMode::refresh()
{
    auto message = QDBusMessage::createMethodCall(SERVICE, PATH, PROPS, QStringLiteral("GetAll"));
    message << SERVICE;
    const QDBusMessage reply = QDBusConnection::systemBus().call(message, QDBus::Block, 1000);
    const QVariantMap values = reply.type() == QDBusMessage::ReplyMessage
        ? qdbus_cast<QVariantMap>(reply.arguments().value(0)) : QVariantMap();

    QStringList offered; // the service lists them from saver to performance
    for (const auto &entry : qdbus_cast<QList<QVariantMap>>(values.value(QStringLiteral("Profiles"))))
        offered << entry.value(QStringLiteral("Profile")).toString();
    const QString active = values.value(QStringLiteral("ActiveProfile")).toString();

    m_profiles = offered;
    m_profile = active.isEmpty() ? QStringLiteral("unavailable") : active;
    Q_EMIT changed();
}

void PowerMode::next()
{
    if (m_profiles.isEmpty())
        return;
    auto message = QDBusMessage::createMethodCall(SERVICE, PATH, PROPS, QStringLiteral("Set"));
    message << SERVICE << QStringLiteral("ActiveProfile")
            << QVariant::fromValue(QDBusVariant(m_profiles.value((m_profiles.indexOf(m_profile) + 1) % m_profiles.size())));
    // Not waited for: switching can take a moment, and PropertiesChanged tells us the result.
    QDBusConnection::systemBus().asyncCall(message);
}
