#include "nightlight.h"
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusServiceWatcher>

static const QString SERVICE = QStringLiteral("org.kde.KWin.NightLight");
static const QString PATH = QStringLiteral("/org/kde/KWin/NightLight");
static const QString PROPS = QStringLiteral("org.freedesktop.DBus.Properties");

// shortcut: blocking calls with a 1 s cap; go async if the panel ever stutters.
static QDBusMessage call(const QString &iface, const QString &method, const QVariantList &args)
{
    auto message = QDBusMessage::createMethodCall(SERVICE, PATH, iface, method);
    message.setArguments(args);
    return QDBusConnection::sessionBus().call(message, QDBus::Block, 1000);
}

NightLight::NightLight(QObject *parent) : QObject(parent)
{
    QDBusConnection::sessionBus().connect(SERVICE, PATH, PROPS, QStringLiteral("PropertiesChanged"),
                                          this, SLOT(propertiesChanged(QString,QVariantMap)));
    auto watcher = new QDBusServiceWatcher(SERVICE, QDBusConnection::sessionBus(),
                                           QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, [this] {
        m_cookie = 0; // a restarted KWin has forgotten our request
        refresh();
    });
    refresh();
}

NightLight::~NightLight()
{
    // plasmashell outlives a removed widget, so KWin would keep the suspension.
    if (m_cookie)
        call(SERVICE, QStringLiteral("uninhibit"), {m_cookie});
}

void NightLight::refresh()
{
    const QDBusMessage reply = call(PROPS, QStringLiteral("GetAll"), {SERVICE});
    m_values = reply.type() == QDBusMessage::ReplyMessage
        ? qdbus_cast<QVariantMap>(reply.arguments().value(0)) : QVariantMap();
    Q_EMIT changed();
}

void NightLight::propertiesChanged(const QString &iface, const QVariantMap &values)
{
    if (iface != SERVICE)
        return;
    m_values.insert(values);
    Q_EMIT changed();
}

QString NightLight::state() const
{
    if (!m_values.value(QStringLiteral("enabled")).toBool())
        return QStringLiteral("unavailable");
    if (m_values.value(QStringLiteral("inhibited")).toBool())
        return m_cookie ? QStringLiteral("suspended") : QStringLiteral("elsewhere");
    return m_values.value(QStringLiteral("targetTemperature")).toUInt() >= 6500
        ? QStringLiteral("waiting") : QStringLiteral("on");
}

void NightLight::toggle()
{
    if (m_cookie) {
        call(SERVICE, QStringLiteral("uninhibit"), {m_cookie});
        m_cookie = 0;
    } else if (state() == QLatin1String("on") || state() == QLatin1String("waiting")) {
        const QDBusMessage reply = call(SERVICE, QStringLiteral("inhibit"), {});
        if (reply.type() == QDBusMessage::ReplyMessage)
            m_cookie = reply.arguments().value(0).toUInt();
    }
    refresh();
}
