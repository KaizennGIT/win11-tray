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
    Q_PROPERTY(QString icon READ icon NOTIFY changed) // for the panel: wired, Wi-Fi bars or disconnected
public:
    explicit Wifi(QObject *parent = nullptr);
    QString state() const { return m_state; }
    QVariantList networks() const { return m_networks; }
    QString icon() const { return m_icon; }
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
    QString m_icon = QStringLiteral("network-wired-unavailable");
    QSet<QString> m_errors; // ssids whose last attempt failed
};
