#pragma once
#include <QObject>
#include <QPointer>
#include <QVariantList>
#include <qqmlregistration.h>
#include <PulseAudioQt/Sink>

// Volume and mute of the default output device, kept up to date.
class Volume : public QObject {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QVariantList outputs READ outputs NOTIFY changed) // {name, label, current}
    Q_PROPERTY(bool available READ available NOTIFY changed) // false: no output device or no server
    Q_PROPERTY(int percent READ percent WRITE setPercent NOTIFY changed)
    Q_PROPERTY(bool muted READ muted WRITE setMuted NOTIFY changed)
    Q_PROPERTY(QString device READ device NOTIFY changed)
public:
    explicit Volume(QObject *parent = nullptr);
    bool available() const { return sink; }
    int percent() const;
    void setPercent(int percent);
    bool muted() const { return sink && sink->isMuted(); }
    void setMuted(bool muted);
    QVariantList outputs() const;
    Q_INVOKABLE void setOutput(const QString &name); // make it the default device
    QString device() const { return sink ? sink->description() : QString(); }
signals:
    void changed();
private:
    void attach();
    QPointer<PulseAudioQt::Sink> sink;
};
