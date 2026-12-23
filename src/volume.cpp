#include "volume.h"
#include <PulseAudioQt/Context>
#include <PulseAudioQt/Server>

using namespace PulseAudioQt;

Volume::Volume(QObject *parent) : QObject(parent)
{
    Context *context = Context::instance();
    connect(context->server(), &Server::defaultSinkChanged, this, &Volume::attach);
    connect(context, &Context::sinkAdded, this, &Volume::attach);
    connect(context, &Context::sinkRemoved, this, &Volume::attach);
    connect(context, &Context::stateChanged, this, &Volume::attach);
    attach();
}

void Volume::attach()
{
    Context *context = Context::instance();
    Sink *next = context->server()->defaultSink();
    // Right after a device is unplugged the server can still name the deleted sink.
    // Only compare the pointer until we know it is still in the list.
    if (!context->sinks().contains(next))
        next = nullptr;
    if (sink != next) {
        if (sink)
            sink->disconnect(this);
        sink = next;
        if (sink) {
            connect(sink, &Sink::volumeChanged, this, &Volume::changed);
            connect(sink, &Sink::mutedChanged, this, &Volume::changed);
            connect(sink, &Sink::descriptionChanged, this, &Volume::changed);
        }
    }
    emit changed();
}

int Volume::percent() const
{
    return sink ? qRound(sink->volume() * 100.0 / normalVolume()) : 0;
}

void Volume::setPercent(int percent)
{
    if (!sink)
        return;
    sink->setVolume(qBound(0, percent, 100) * normalVolume() / 100);
    if (percent > 0 && sink->isMuted())
        sink->setMuted(false); // moving the slider unmutes, like Windows
}

void Volume::setMuted(bool muted)
{
    if (sink)
        sink->setMuted(muted);
}
