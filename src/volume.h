#pragma once
#include <QElapsedTimer>
#include <QObject>
#include <QPointer>
#include <QVariantList>
#include <qqmlregistration.h>
#include <PulseAudioQt/Device>

// Volume and mute of the default output (or, with input: true, microphone), kept up to date.
class Volume : public QObject {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool input READ input WRITE setInput NOTIFY changed)
    Q_PROPERTY(QVariantList devices READ devices NOTIFY changed) // {name, label, current}
    Q_PROPERTY(bool available READ available NOTIFY changed) // false: no output device or no server
    Q_PROPERTY(int percent READ percent WRITE setPercent NOTIFY changed)
    Q_PROPERTY(bool muted READ muted WRITE setMuted NOTIFY changed)
    Q_PROPERTY(QString device READ device NOTIFY changed)
public:
    explicit Volume(QObject *parent = nullptr);
    bool available() const { return current; }
    int percent() const;
    void setPercent(int percent);
    bool muted() const { return current && current->isMuted(); }
    void setMuted(bool muted);
    bool input() const { return isInput; }
    void setInput(bool input);
    QVariantList devices() const;
    Q_INVOKABLE void setDevice(const QString &name); // make it the default device
    Q_INVOKABLE void wheel(int delta); // mouse wheel angle; one notch (120) = 5%
    QString device() const { return current ? current->description() : QString(); }
signals:
    void changed();
private:
    void attach();
    QList<PulseAudioQt::Device *> all() const;
    QPointer<PulseAudioQt::Device> current;
    bool isInput = false;
    int wheelRest = 0;
    int wheelTarget = 0;
    QElapsedTimer lastWheel;
};
