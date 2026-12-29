#include "volume.h"
#include <PulseAudioQt/Context>
#include <PulseAudioQt/Server>
#include <PulseAudioQt/Sink>
#include <PulseAudioQt/Source>

using namespace PulseAudioQt;

Volume::Volume(QObject *parent) : QObject(parent)
{
    Context *context = Context::instance();
    connect(context->server(), &Server::defaultSinkChanged, this, &Volume::attach);
    connect(context->server(), &Server::defaultSourceChanged, this, &Volume::attach);
    connect(context, &Context::sinkAdded, this, &Volume::attach);
    connect(context, &Context::sinkRemoved, this, &Volume::attach);
    connect(context, &Context::sourceAdded, this, &Volume::attach);
    connect(context, &Context::sourceRemoved, this, &Volume::attach);
    connect(context, &Context::stateChanged, this, &Volume::attach);
    attach();
}

void Volume::setInput(bool input)
{
    isInput = input;
    attach();
}

QList<Device *> Volume::all() const
{
    QList<Device *> list;
    if (isInput) {
        for (Source *s : Context::instance()->sources()) {
            if (!s->name().endsWith(QLatin1String(".monitor"))) // "what you hear" loopbacks, not mics
                list << s;
        }
    } else {
        for (Sink *s : Context::instance()->sinks())
            list << s;
    }
    return list;
}

void Volume::attach()
{
    Server *server = Context::instance()->server();
    Device *next = isInput ? static_cast<Device *>(server->defaultSource())
                           : static_cast<Device *>(server->defaultSink());
    // Right after a device is unplugged the server can still name the deleted one.
    // Only compare the pointer until we know it is still in the list.
    if (!all().contains(next))
        next = nullptr;
    if (current != next) {
        if (current)
            current->disconnect(this);
        current = next;
        lastWheel.invalidate();
        if (current) {
            connect(current, &Device::volumeChanged, this, &Volume::changed);
            connect(current, &Device::mutedChanged, this, &Volume::changed);
            connect(current, &Device::descriptionChanged, this, &Volume::changed);
        }
    }
    emit changed();
}

QVariantList Volume::devices() const
{
    QVariantList list;
    for (Device *d : all())
        list << QVariantMap{{"name", d->name()}, {"label", d->description()}, {"current", d == current}};
    return list;
}

void Volume::setDevice(const QString &name)
{
    // Looked up by name: the device in a clicked row may be gone by now.
    for (Device *d : all()) {
        if (d->name() == name) {
            d->setDefault(true);
            return;
        }
    }
}

int Volume::percent() const
{
    return current ? qRound(current->volume() * 100.0 / normalVolume()) : 0;
}

void Volume::setPercent(int percent)
{
    if (!current)
        return;
    current->setVolume(qBound(0, percent, 100) * normalVolume() / 100);
    // Raising output unmutes, like Windows. A muted mic stays muted until clicked.
    if (!isInput && percent > 0 && current->isMuted())
        current->setMuted(false);
}

void Volume::setMuted(bool muted)
{
    if (current)
        current->setMuted(muted);
}

void Volume::wheel(int delta)
{
    if (!current)
        return;
    wheelRest += delta; // touchpads send small pieces, so save up the remainder
    const int steps = wheelRest / 24;
    wheelRest -= steps * 24;
    if (!steps)
        return;
    // The server answers late, so during a fast scroll build on our own last value.
    const bool scrolling = lastWheel.isValid() && lastWheel.elapsed() < 250;
    wheelTarget = qBound(0, (scrolling ? wheelTarget : percent()) + steps, 100);
    lastWheel.start();
    setPercent(wheelTarget);
}
