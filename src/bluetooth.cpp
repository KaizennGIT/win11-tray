#include "bluetooth.h"
#include <BluezQt/Adapter>
#include <BluezQt/Device>
#include <BluezQt/InitManagerJob>
#include <BluezQt/PendingCall>
#include <BluezQt/Rfkill>
#include <algorithm>

using BluezQt::Manager;

Bluetooth::Bluetooth(QObject *parent) : QObject(parent)
{
    connect(&manager, &Manager::operationalChanged, this, &Bluetooth::changed);
    connect(&manager, &Manager::adapterAdded, this, &Bluetooth::changed);
    connect(&manager, &Manager::adapterRemoved, this, &Bluetooth::changed);
    connect(&manager, &Manager::adapterChanged, this, &Bluetooth::changed);
    connect(&manager, &Manager::deviceAdded, this, &Bluetooth::changed);
    connect(&manager, &Manager::deviceRemoved, this, &Bluetooth::changed);
    connect(&manager, &Manager::deviceChanged, this, &Bluetooth::changed);
    connect(manager.rfkill(), &BluezQt::Rfkill::stateChanged, this, &Bluetooth::changed);
    // Powering on can be refused while the unblock is still in flight, so ask again once it lands.
    connect(&manager, &Manager::bluetoothBlockedChanged, this, [this](bool blocked) {
        if (!blocked && wantOn)
            setPowered(true);
        wantOn = false;
        Q_EMIT changed();
    });
    BluezQt::InitManagerJob *job = manager.init();
    connect(job, &BluezQt::InitManagerJob::result, this, &Bluetooth::changed);
    job->start();
}

QString Bluetooth::state() const
{
    const auto rfkill = manager.rfkill()->state();
    if (rfkill == BluezQt::Rfkill::HardBlocked)
        return QStringLiteral("blocked");
    if (rfkill == BluezQt::Rfkill::SoftBlocked)
        return QStringLiteral("off"); // even with no adapter: some vanish while blocked
    const auto adapters = manager.adapters();
    if (adapters.isEmpty())
        return QStringLiteral("unavailable");
    // not usableAdapter(): it is null both when off and when there is no adapter
    const bool powered = std::any_of(adapters.begin(), adapters.end(), [](const auto &a) { return a->isPowered(); });
    return powered ? QStringLiteral("on") : QStringLiteral("off");
}

QVariantList Bluetooth::devices() const
{
    QVariantList list;
    for (const auto &d : manager.devices()) {
        if (!d->isPaired())
            continue;
        const QString address = d->address();
        list << QVariantMap{{"address", address}, {"name", d->name()}, {"icon", d->icon()},
                            {"connected", d->isConnected()}, {"busy", busy.value(address)},
                            {"error", errors.value(address)}};
    }
    // Stable order: a row must not jump away from the pointer when it connects.
    std::sort(list.begin(), list.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value("name").toString().localeAwareCompare(b.toMap().value("name").toString()) < 0;
    });
    return list;
}

void Bluetooth::setPowered(bool on)
{
    for (const auto &adapter : manager.adapters())
        adapter->setPowered(on);
}

void Bluetooth::toggle()
{
    const QString now = state();
    if (now != QLatin1String("on") && now != QLatin1String("off"))
        return;
    const bool on = now == QLatin1String("off");
    wantOn = on && manager.isBluetoothBlocked();
    // Same two steps as Plasma's own applet, so both stay in agreement (and "off" survives a reboot).
    manager.setBluetoothBlocked(!on);
    setPowered(on);
}

void Bluetooth::toggleDevice(const QString &address)
{
    if (busy.contains(address))
        return;
    for (const auto &d : manager.devices()) {
        if (d->address() != address || !d->isPaired())
            continue;
        const bool disconnecting = d->isConnected();
        busy.insert(address, disconnecting ? QStringLiteral("Disconnecting…") : QStringLiteral("Connecting…"));
        errors.remove(address);
        BluezQt::PendingCall *call = disconnecting ? d->disconnectFromDevice() : d->connectToDevice();
        connect(call, &BluezQt::PendingCall::finished, this, [this, address, disconnecting](BluezQt::PendingCall *done) {
            busy.remove(address);
            if (done->error() && done->error() != BluezQt::PendingCall::AlreadyConnected)
                errors.insert(address, disconnecting ? QStringLiteral("Couldn’t disconnect")
                                                     : QStringLiteral("Couldn’t connect. Wake it and retry"));
            Q_EMIT changed();
        });
        Q_EMIT changed();
        return;
    }
}

void Bluetooth::clearErrors()
{
    errors.clear();
    Q_EMIT changed();
}
