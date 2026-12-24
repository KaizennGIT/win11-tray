#pragma once
#include <QObject>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// KWin's Night Light on Plasma 6.8: apps can only suspend it, never force it on.
class NightLight : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    // "unavailable" (not set up), "on", "waiting" (scheduled, still daytime),
    // "suspended" (by us), "elsewhere" (suspended by something else)
    Q_PROPERTY(QString state READ state NOTIFY changed)
public:
    explicit NightLight(QObject *parent = nullptr);
    ~NightLight() override;
    QString state() const;
    Q_INVOKABLE void toggle();
Q_SIGNALS:
    void changed();
private Q_SLOTS:
    void propertiesChanged(const QString &iface, const QVariantMap &values);
private:
    void refresh();
    QVariantMap m_values;
    uint m_cookie = 0; // KWin's cookies start at 1, so 0 means we hold none
};
