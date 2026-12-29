#pragma once
#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

// Power profile (saver, balanced, performance) from tuned-ppd or power-profiles-daemon.
class PowerMode : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    // "unavailable" (no service), "power-saver", "balanced", "performance"
    Q_PROPERTY(QString profile READ profile NOTIFY changed)
public:
    explicit PowerMode(QObject *parent = nullptr);
    QString profile() const { return m_profile; }
    Q_INVOKABLE void next(); // switch to the next profile this machine offers
Q_SIGNALS:
    void changed();
private Q_SLOTS:
    void refresh();
private:
    QString m_profile = QStringLiteral("unavailable");
    QStringList m_profiles;
};
