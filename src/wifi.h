#pragma once
#include <QObject>
#include <QSet>
#include <QTimer>
#include <QVariantList>
#include <qqmlregistration.h>
#include <NetworkManagerQt/ActiveConnection>
#include <NetworkManagerQt/WirelessDevice>

// Wi-Fi power, nearby networks, connect and disconnect. Passwords are asked for by
// Plasma's own NetworkManager agent, never by us.
class Wifi : public QObject {
    Q_OBJECT
    QML_ELEMENT
    // "unavailable" (no adapter or no NetworkManager), "blocked" (hardware switch), "off", "on"
    Q_PROPERTY(QString state READ state NOTIFY changed)
    // {ssid, strength 0-4, secured, supported, saved, connected, connecting, error}
    Q_PROPERTY(QVariantList networks READ networks NOTIFY changed)
public:
    explicit Wifi(QObject *parent = nullptr);
    QString state() const { return m_state; }
    QVariantList networks() const { return m_networks; }
    Q_INVOKABLE void toggle();
    Q_INVOKABLE void toggleNetwork(const QString &ssid);
    Q_INVOKABLE void scan();
    Q_INVOKABLE void clearErrors();
signals:
    void changed();
private:
    NetworkManager::WirelessDevice::Ptr device() const;
    void watchDevice();
    void watchAttempt(const QString &ssid, const QString &activePath, const QString &createdProfile);
    void refresh();
    QTimer m_refresh; // folds bursts of NetworkManager signals into one update
    QString m_state = QStringLiteral("unavailable");
    QVariantList m_networks;
    QSet<QString> m_errors; // ssids whose last attempt failed
};
