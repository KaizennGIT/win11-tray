#pragma once
#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// Screens Plasma can dim (laptop panel, or monitors over DDC/CI), via PowerDevil.
class Brightness : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    // One {name, label, percent} per screen; empty if none can be controlled.
    Q_PROPERTY(QVariantList displays READ displays NOTIFY changed)
public:
    explicit Brightness(QObject *parent = nullptr);
    QVariantList displays() const { return m_displays; }
    Q_INVOKABLE void setPercent(const QString &name, int percent);
Q_SIGNALS:
    void changed();
private Q_SLOTS:
    void refresh();
    void onBrightness(const QString &name, int value);
private:
    void store(int index, int percent);
    QVariantList m_displays;
};
