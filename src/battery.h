#pragma once
#include <QObject>
#include <QtQml/qqmlregistration.h>

// The laptop's battery, as UPower's combined "display device". Absent on a desktop.
class Battery : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool present READ present NOTIFY changed)
    Q_PROPERTY(int percent READ percent NOTIFY changed)
    Q_PROPERTY(QString icon READ icon NOTIFY changed)
public:
    explicit Battery(QObject *parent = nullptr);
    bool present() const { return m_present; }
    int percent() const { return m_percent; }
    QString icon() const { return m_icon; }
Q_SIGNALS:
    void changed();
private Q_SLOTS:
    void refresh();
private:
    bool m_present = false;
    int m_percent = 0;
    QString m_icon;
};
