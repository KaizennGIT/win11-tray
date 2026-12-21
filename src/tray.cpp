#include "tray.h"
#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDirIterator>
#include <QFileInfo>
#include <QImage>
#include <QtEndian>

static const QString WATCHER = QStringLiteral("org.kde.StatusNotifierWatcher");
static const QString WATCHER_PATH = QStringLiteral("/StatusNotifierWatcher");
static const QString ITEM = QStringLiteral("org.kde.StatusNotifierItem");
static const QString PROPS = QStringLiteral("org.freedesktop.DBus.Properties");

template <typename F>
static void asyncCall(QObject *owner, const QDBusMessage &msg, F done)
{
    auto *w = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(msg), owner);
    QObject::connect(w, &QDBusPendingCallWatcher::finished, owner, [done](QDBusPendingCallWatcher *w) {
        done(w->reply());
        w->deleteLater();
    });
}

// Pick the biggest image from an a(iiay) list. Data comes from other apps, so check sizes.
static QImage largestPixmap(const QVariant &value)
{
    QImage best;
    if (!value.canConvert<QDBusArgument>())
        return best;
    const QDBusArgument arg = value.value<QDBusArgument>();
    if (arg.currentSignature() != QLatin1String("a(iiay)"))
        return best;
    arg.beginArray();
    while (!arg.atEnd()) {
        int w = 0, h = 0;
        QByteArray bytes;
        arg.beginStructure();
        arg >> w >> h >> bytes;
        arg.endStructure();
        if (w <= best.width() || w <= 0 || h <= 0 || w > 1024 || h > 1024 || bytes.size() < w * h * 4)
            continue;
        QImage img(w, h, QImage::Format_ARGB32);
        for (int y = 0; y < h; ++y) // pixels arrive in network (big-endian) byte order
            qFromBigEndian<quint32>(bytes.constData() + y * w * 4, w, img.scanLine(y));
        best = img;
    }
    arg.endArray();
    return best;
}

// Some apps ship icons in their own folder instead of the system theme.
static QString fileInDir(const QString &dir, const QString &name)
{
    if (dir.isEmpty())
        return {};
    QString found;
    qint64 size = -1;
    QDirIterator it(dir, {name + ".png", name + ".svg"}, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        if (it.fileInfo().size() > size) {
            size = it.fileInfo().size();
            found = it.filePath();
        }
    }
    return found;
}

TrayItem::TrayItem(const QString &id, QObject *parent) : QObject(parent), id(id)
{
    const int slash = id.indexOf('/');
    service = slash < 0 ? id : id.left(slash);
    path = slash < 0 ? QStringLiteral("/StatusNotifierItem") : id.mid(slash);
    for (const char *sig : {"NewIcon", "NewAttentionIcon", "NewTitle", "NewToolTip", "NewStatus"})
        QDBusConnection::sessionBus().connect(service, path, ITEM, sig, this, SLOT(refresh()));
    refresh();
}

void TrayItem::refresh()
{
    auto msg = QDBusMessage::createMethodCall(service, path, PROPS, "GetAll");
    msg << ITEM;
    asyncCall(this, msg, [this](const QDBusMessage &reply) {
        QDBusPendingReply<QVariantMap> r(reply);
        if (r.isError())
            return;
        const QVariantMap p = r.value();
        const bool alert = p.value("Status").toString() == QLatin1String("NeedsAttention");
        const QString prefix = alert ? "Attention" : "";
        QString name = p.value(prefix + "IconName").toString();
        QImage image = largestPixmap(p.value(prefix + "IconPixmap"));
        if (name.isEmpty() && image.isNull()) {
            name = p.value("IconName").toString();
            image = largestPixmap(p.value("IconPixmap"));
        }
        const QString file = fileInDir(p.value("IconThemePath").toString(), name);
        if (!file.isEmpty())
            icon = file;
        else if (!name.isEmpty())
            icon = name;
        else
            icon = image;

        label = p.value("Title").toString();
        detail.clear();
        const QVariant tip = p.value("ToolTip");
        if (tip.canConvert<QDBusArgument>()) {
            const QDBusArgument arg = tip.value<QDBusArgument>();
            if (arg.currentSignature() == QLatin1String("(sa(iiay)ss)")) {
                QString iconName, title, text;
                arg.beginStructure();
                arg >> iconName;
                arg.beginArray();
                arg.endArray();
                arg >> title >> text;
                arg.endStructure();
                if (!title.isEmpty())
                    label = title;
                detail = text;
            }
        }
        if (label.isEmpty())
            label = p.value("Id").toString();
        emit changed();
    });
}

void TrayItem::call(const QString &method, int x, int y)
{
    auto msg = QDBusMessage::createMethodCall(service, path, ITEM, method);
    msg << x << y;
    QDBusConnection::sessionBus().asyncCall(msg);
}

TrayModel::TrayModel(QObject *parent)
    : QAbstractListModel(parent),
      watcher(WATCHER, QDBusConnection::sessionBus(), QDBusServiceWatcher::WatchForOwnerChange)
{
    static int count = 0;
    hostName = QStringLiteral("org.kde.StatusNotifierHost-%1-%2")
                   .arg(QCoreApplication::applicationPid()).arg(++count + 100);
    auto bus = QDBusConnection::sessionBus();
    bus.registerService(hostName);
    bus.connect(WATCHER, WATCHER_PATH, WATCHER, "StatusNotifierItemRegistered", this, SLOT(add(QString)));
    bus.connect(WATCHER, WATCHER_PATH, WATCHER, "StatusNotifierItemUnregistered", this, SLOT(remove(QString)));
    connect(&watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, [this] {
        clear(); // the watcher restarted: start over
        connectToWatcher();
    });
    connectToWatcher();
}

void TrayModel::connectToWatcher()
{
    auto reg = QDBusMessage::createMethodCall(WATCHER, WATCHER_PATH, WATCHER, "RegisterStatusNotifierHost");
    reg << hostName;
    QDBusConnection::sessionBus().asyncCall(reg);

    auto get = QDBusMessage::createMethodCall(WATCHER, WATCHER_PATH, PROPS, "Get");
    get << WATCHER << QStringLiteral("RegisteredStatusNotifierItems");
    asyncCall(this, get, [this](const QDBusMessage &reply) {
        QDBusPendingReply<QVariant> r(reply);
        if (r.isError()) {
            qWarning() << "tray: no StatusNotifierWatcher:" << r.error().message();
            return;
        }
        for (const QString &id : r.value().toStringList())
            add(id);
    });
}

void TrayModel::add(const QString &id)
{
    for (auto *item : items)
        if (item->id == id)
            return;
    auto *item = new TrayItem(id, this);
    connect(item, &TrayItem::changed, this, [this, item] {
        const int row = items.indexOf(item);
        if (row >= 0)
            emit dataChanged(index(row), index(row));
    });
    beginInsertRows({}, items.size(), items.size());
    items.append(item);
    endInsertRows();
}

void TrayModel::remove(const QString &id)
{
    for (int row = 0; row < items.size(); ++row) {
        if (items[row]->id != id)
            continue;
        beginRemoveRows({}, row, row);
        items.takeAt(row)->deleteLater();
        endRemoveRows();
        return;
    }
}

void TrayModel::clear()
{
    beginResetModel();
    for (auto *item : items)
        item->deleteLater();
    items.clear();
    endResetModel();
}

int TrayModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : items.size();
}

QVariant TrayModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid))
        return {};
    const TrayItem *item = items[index.row()];
    switch (role) {
    case IconRole: return item->icon;
    case LabelRole: return item->label;
    case DetailRole: return item->detail;
    }
    return {};
}

QHash<int, QByteArray> TrayModel::roleNames() const
{
    return {{IconRole, "iconSource"}, {LabelRole, "label"}, {DetailRole, "detail"}};
}

void TrayModel::activate(int row, int x, int y)
{
    if (row >= 0 && row < items.size())
        items[row]->call("Activate", x, y);
}

void TrayModel::secondaryActivate(int row, int x, int y)
{
    if (row >= 0 && row < items.size())
        items[row]->call("SecondaryActivate", x, y);
}
