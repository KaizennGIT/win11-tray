#include "wifi.h"
#include <NetworkManagerQt/AccessPoint>
#include <NetworkManagerQt/Connection>
#include <NetworkManagerQt/Manager>
#include <NetworkManagerQt/Settings>
#include <NetworkManagerQt/WirelessSetting>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <algorithm>
#include <memory>

namespace NM = NetworkManager;

static QString ssidOf(const NM::Connection::Ptr &c)
{
    if (!c)
        return {};
    const auto wifi = c->settings()->setting(NM::Setting::Wireless).dynamicCast<NM::WirelessSetting>();
    return wifi ? QString::fromUtf8(wifi->ssid()) : QString();
}

static NM::Connection::Ptr savedFor(const NM::WirelessDevice::Ptr &dev, const QString &ssid)
{
    for (const auto &c : dev->availableConnections())
        if (ssidOf(c) == ssid)
            return c;
    return {};
}

// We can create a profile for open, OWE and WPA-Personal. WEP and work/school logins need more setup.
static bool canCreate(const NM::AccessPoint::Ptr &ap)
{
    const auto flags = ap->wpaFlags() | ap->rsnFlags();
    if (!ap->capabilities().testFlag(NM::AccessPoint::Privacy) && !flags)
        return true; // open
    return flags.testFlag(NM::AccessPoint::KeyMgmtPsk) || flags.testFlag(NM::AccessPoint::KeyMgmtSAE)
        || flags.testFlag(NM::AccessPoint::KeyMgmtOWE) || flags.testFlag(NM::AccessPoint::KeyMgmtOWETM);
}

Wifi::Wifi(QObject *parent) : QObject(parent)
{
    m_refresh.setSingleShot(true);
    m_refresh.setInterval(100);
    connect(&m_refresh, &QTimer::timeout, this, &Wifi::refresh);
    const auto later = [this] { m_refresh.start(); };
    const auto devicesChanged = [this] { watchDevice(); };
    connect(NM::notifier(), &NM::Notifier::deviceAdded, this, devicesChanged);
    connect(NM::notifier(), &NM::Notifier::deviceRemoved, this, devicesChanged);
    connect(NM::notifier(), &NM::Notifier::serviceAppeared, this, devicesChanged);
    connect(NM::notifier(), &NM::Notifier::serviceDisappeared, this, devicesChanged);
    connect(NM::notifier(), &NM::Notifier::wirelessEnabledChanged, this, later);
    connect(NM::notifier(), &NM::Notifier::wirelessHardwareEnabledChanged, this, later);
    watchDevice();
}

// shortcut: uses the first Wi-Fi adapter only, add a picker if anyone has two.
NM::WirelessDevice::Ptr Wifi::device() const
{
    for (const auto &d : NM::networkInterfaces())
        if (d->type() == NM::Device::Wifi && d->managed())
            return d.objectCast<NM::WirelessDevice>();
    return {};
}

// A cable wins over Wi-Fi. Looks at the adapters themselves, so a VPN on top changes nothing.
static QString linkIcon(const NM::WirelessDevice::Ptr &wifi)
{
    for (const auto &d : NM::networkInterfaces())
        if (d->type() == NM::Device::Ethernet && d->state() == NM::Device::Activated)
            return QStringLiteral("network-wired-activated");
    if (!wifi)
        return QStringLiteral("network-wired-unavailable");
    const auto ap = wifi->state() == NM::Device::Activated ? wifi->activeAccessPoint() : NM::AccessPoint::Ptr();
    if (!ap)
        return QStringLiteral("network-wireless-disconnected");
    static const char *const bars[] = {"none", "weak", "ok", "good", "excellent"};
    return QStringLiteral("network-wireless-signal-") + bars[std::clamp((ap->signalStrength() + 24) / 25, 0, 4)];
}

void Wifi::watchDevice()
{
    for (const auto &d : NM::networkInterfaces())
        connect(d.data(), &NM::Device::stateChanged, &m_refresh,
                static_cast<void (QTimer::*)()>(&QTimer::start), Qt::UniqueConnection);
    if (const auto dev = device()) {
        const auto later = static_cast<void (QTimer::*)()>(&QTimer::start);
        connect(dev.data(), &NM::Device::stateChanged, &m_refresh, later, Qt::UniqueConnection);
        connect(dev.data(), &NM::Device::activeConnectionChanged, &m_refresh, later, Qt::UniqueConnection);
        connect(dev.data(), &NM::Device::availableConnectionChanged, &m_refresh, later, Qt::UniqueConnection);
        connect(dev.data(), &NM::WirelessDevice::networkAppeared, &m_refresh, later, Qt::UniqueConnection);
        connect(dev.data(), &NM::WirelessDevice::networkDisappeared, &m_refresh, later, Qt::UniqueConnection);
    }
    refresh();
}

void Wifi::refresh()
{
    const auto dev = device();
    const QString state = !dev ? QStringLiteral("unavailable")
        : !NM::isWirelessHardwareEnabled() ? QStringLiteral("blocked")
        : !NM::isWirelessEnabled() ? QStringLiteral("off") : QStringLiteral("on");

    QVariantList list;
    if (state == QLatin1String("on")) {
        const auto active = dev->activeConnection();
        const QString current = active ? ssidOf(active->connection()) : QString();
        const bool up = dev->state() == NM::Device::Activated;
        for (const auto &net : dev->networks()) {
            const auto ap = net->referenceAccessPoint();
            if (!ap)
                continue;
            // Signal is stored as bars, so small wobbles don't redraw the list.
            connect(net.data(), &NM::WirelessNetwork::signalStrengthChanged, &m_refresh,
                    static_cast<void (QTimer::*)()>(&QTimer::start), Qt::UniqueConnection);
            const QString ssid = net->ssid();
            const bool mine = ssid == current;
            const bool saved = !savedFor(dev, ssid).isNull();
            list << QVariantMap{
                {"ssid", ssid},
                {"strength", std::clamp((net->signalStrength() + 24) / 25, 0, 4)},
                {"secured", ap->capabilities().testFlag(NM::AccessPoint::Privacy)},
                {"supported", saved || canCreate(ap)},
                {"saved", saved},
                {"connected", mine && up},
                {"connecting", mine && !up},
                {"error", m_errors.contains(ssid)}};
        }
    }
    // Current network, then strongest, then by name. Comparing bars, not percent, keeps rows steadier.
    std::sort(list.begin(), list.end(), [](const QVariant &a, const QVariant &b) {
        const auto x = a.toMap(), y = b.toMap();
        const auto rank = [](const QVariantMap &m) {
            return m["connected"].toBool() || m["connecting"].toBool() ? 0 : 1;
        };
        if (rank(x) != rank(y))
            return rank(x) < rank(y);
        if (x["strength"] != y["strength"])
            return x["strength"].toInt() > y["strength"].toInt();
        return x["ssid"].toString().localeAwareCompare(y["ssid"].toString()) < 0;
    });

    const QString icon = linkIcon(dev);
    if (state == m_state && list == m_networks && icon == m_icon)
        return;
    m_icon = icon;
    m_state = state;
    m_networks = list;
    Q_EMIT changed();
}

void Wifi::toggle()
{
    if (m_state == QLatin1String("on") || m_state == QLatin1String("off"))
        NM::setWirelessEnabled(m_state == QLatin1String("off"));
}

void Wifi::scan()
{
    // NetworkManager refuses scans that come too close together; that is fine to ignore.
    if (const auto dev = device())
        dev->requestScan();
}

void Wifi::clearErrors()
{
    m_errors.clear();
    refresh();
}

void Wifi::toggleNetwork(const QString &ssid)
{
    const auto dev = device();
    if (!dev || m_state != QLatin1String("on"))
        return;
    const auto active = dev->activeConnection();
    if (active && ssidOf(active->connection()) == ssid) {
        NM::deactivateConnection(active->path()); // also cancels an attempt in progress
        return;
    }
    const auto net = dev->findNetwork(ssid);
    if (!net || !net->referenceAccessPoint())
        return;
    m_errors.remove(ssid);
    const auto saved = savedFor(dev, ssid);
    if (!saved && !canCreate(net->referenceAccessPoint()))
        return;

    // Empty settings: NetworkManager fills in the name and security type from the access point.
    const QDBusPendingCall call = saved
        ? QDBusPendingCall(NM::activateConnection(saved->path(), dev->uni(), QString()))
        : QDBusPendingCall(NM::addAndActivateConnection(NMVariantMapMap(), dev->uni(),
                                                        net->referenceAccessPoint()->uni()));
    auto *watcher = new QDBusPendingCallWatcher(call, this);
    const bool creating = saved.isNull();
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, ssid, creating](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        if (w->isError()) {
            m_errors.insert(ssid);
            refresh();
            return;
        }
        const QVariantList out = w->reply().arguments();
        const auto path = [&out](int i) { return out.value(i).value<QDBusObjectPath>().path(); };
        // add-and-activate returns (profile, active); activate returns (active).
        watchAttempt(ssid, path(creating ? 1 : 0), creating ? path(0) : QString());
    });
}

// Waits for one attempt to succeed or die. A profile we created that never connected is removed.
void Wifi::watchAttempt(const QString &ssid, const QString &activePath, const QString &createdProfile)
{
    const auto attempt = NM::findActiveConnection(activePath);
    auto done = std::make_shared<bool>(false);
    const auto finish = [this, ssid, createdProfile, done](bool ok) {
        if (*done)
            return;
        *done = true;
        if (!ok) {
            m_errors.insert(ssid);
            if (!createdProfile.isEmpty())
                if (const auto c = NM::findConnection(createdProfile))
                    c->remove();
        }
        refresh();
    };
    if (!attempt)
        return finish(false);
    // The lambda holds the pointer so the object lives until the attempt ends.
    connect(attempt.data(), &NM::ActiveConnection::stateChanged, this,
            [this, attempt, finish](NM::ActiveConnection::State s) {
        if (s != NM::ActiveConnection::Activated && s != NM::ActiveConnection::Deactivated)
            return;
        finish(s == NM::ActiveConnection::Activated);
        attempt->disconnect(this); // drops this lambda, and with it the last reference
    });
    if (attempt->state() == NM::ActiveConnection::Activated)
        finish(true);
    else
        refresh();
}
