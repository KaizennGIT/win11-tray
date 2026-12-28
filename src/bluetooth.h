#pragma once
#include <QHash>
#include <QObject>
#include <QVariantList>
#include <qqmlregistration.h>
#include <BluezQt/Manager>

// Bluetooth power and the already-paired devices. No discovery or pairing.
class Bluetooth : public QObject {
    Q_OBJECT
    QML_ELEMENT
    // "unavailable" (no adapter or no BlueZ), "blocked" (hardware switch), "off", "on"
    Q_PROPERTY(QString state READ state NOTIFY changed)
    Q_PROPERTY(QVariantList devices READ devices NOTIFY changed) // {address, name, icon, connected, busy, error}
public:
    explicit Bluetooth(QObject *parent = nullptr);
    QString state() const;
    QVariantList devices() const;
    Q_INVOKABLE void toggle();
    Q_INVOKABLE void toggleDevice(const QString &address);
    Q_INVOKABLE void clearErrors();
signals:
    void changed();
private:
    void setPowered(bool on);
    BluezQt::Manager manager;
    QHash<QString, QString> busy;   // address -> "Connecting…" / "Disconnecting…"
    QHash<QString, QString> errors; // address -> what failed
    bool wantOn = false;
};
