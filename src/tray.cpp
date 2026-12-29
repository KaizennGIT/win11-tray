#include "tray.h"
#include <QApplication>
#include <QCoreApplication>
#include <QDateTime>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusObjectPath>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDirIterator>
#include <QDBusConnectionInterface>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QMenu>
#include <QPixmap>
#include <QPointer>
#include <QtEndian>
#include <memory>

static const QString WATCHER = QStringLiteral("org.kde.StatusNotifierWatcher");
static const QString WATCHER_PATH = QStringLiteral("/StatusNotifierWatcher");
static const QString ITEM = QStringLiteral("org.kde.StatusNotifierItem");
static const QString PROPS = QStringLiteral("org.freedesktop.DBus.Properties");
static const QString MENU = QStringLiteral("com.canonical.dbusmenu");

// One menu entry as apps send it: (ia{sv}av), children nested inside variants.
static void fillMenu(QMenu *menu, const QDBusArgument &node, const QString &service,
                     const QString &path, int depth)
{
    int id = 0;
    QVariantMap props;
    QList<QDBusArgument> children;
    node.beginStructure();
    node >> id >> props;
    node.beginArray();
    while (!node.atEnd()) {
        QDBusVariant child;
        node >> child;
        children << child.variant().value<QDBusArgument>();
    }
    node.endArray();
    node.endStructure();

    for (const QDBusArgument &arg : children) {
        if (depth > 8) // data from another app: don't recurse forever
            return;
        // Peek at this child's id and properties (reading a copy leaves arg untouched).
        const QDBusArgument peek = arg;
        int childId = 0;
        QVariantMap p;
        peek.beginStructure();
        peek >> childId >> p;

        if (!p.value("visible", true).toBool())
            continue;
        if (p.value("type").toString() == QLatin1String("separator")) {
            menu->addSeparator();
            continue;
        }
        // dbusmenu marks shortcut letters with "_", Qt uses "&".
        QString label = p.value("label").toString().replace("&", "&&");
        label.replace("__", QChar(1)).replace('_', '&').replace(QChar(1), '_');

        QIcon icon = QIcon::fromTheme(p.value("icon-name").toString());
        QPixmap png;
        if (png.loadFromData(p.value("icon-data").toByteArray()))
            icon = QIcon(png);

        const bool enabled = p.value("enabled", true).toBool();
        if (p.value("children-display").toString() == QLatin1String("submenu")) {
            QMenu *sub = menu->addMenu(icon, label);
            sub->setEnabled(enabled);
            // shortcut: submenus an app only fills on open stay empty; send AboutToShow per submenu if one does.
            fillMenu(sub, arg, service, path, depth + 1);
            continue;
        }
        QAction *action = menu->addAction(icon, label);
        action->setEnabled(enabled);
        if (!p.value("toggle-type").toString().isEmpty()) {
            action->setCheckable(true);
            action->setChecked(p.value("toggle-state").toInt() == 1);
        }
        QObject::connect(action, &QAction::triggered, menu, [service, path, childId] {
            auto msg = QDBusMessage::createMethodCall(service, path, MENU, "Event");
            msg << childId << QStringLiteral("clicked") << QVariant::fromValue(QDBusVariant(QString()))
                << uint(QDateTime::currentSecsSinceEpoch());
            QDBusConnection::sessionBus().asyncCall(msg);
        });
    }
}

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

        menuPath = p.value("Menu").value<QDBusObjectPath>().path();
        menuOnly = p.value("ItemIsMenu").toBool();
        appId = p.value("Id").toString();
        if (appId.startsWith("chrome_status_icon")) { // every Electron app reuses this id
            const uint pid = QDBusConnection::sessionBus().interface()->servicePid(service);
            QFile comm(QStringLiteral("/proc/%1/comm").arg(pid));
            if (comm.open(QIODevice::ReadOnly)) // shortcut: Flatpak apps share a proxy name here
                appId += ':' + QString::fromUtf8(comm.readAll()).trimmed();
        }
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
        if (row < 0)
            return;
        emit dataChanged(index(row), index(row));
        // Only re-sort when the id is new, so an icon update can't undo a drag in progress.
        if (item->placedId != item->appId) {
            item->placedId = item->appId;
            applyOrder();
            emit appIdsChanged();
        }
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
        emit appIdsChanged();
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
    emit appIdsChanged();
}

void TrayModel::move(int from, int to)
{
    if (from < 0 || to < 0 || from >= items.size() || to >= items.size() || from == to)
        return;
    // Qt counts the destination as "insert before this row", hence the +1 going down.
    beginMoveRows({}, from, from, {}, to > from ? to + 1 : to);
    items.move(from, to);
    endMoveRows();
}

int TrayModel::rowOf(const QString &appId) const
{
    for (int i = 0; i < items.size(); ++i)
        if (!appId.isEmpty() && items[i]->appId == appId)
            return i;
    return -1;
}

QStringList TrayModel::appIds() const
{
    QStringList ids;
    for (const TrayItem *item : items)
        if (!item->appId.isEmpty())
            ids << item->appId;
    return ids;
}

void TrayModel::setOrder(const QStringList &order)
{
    if (order == savedOrder)
        return;
    savedOrder = order;
    applyOrder();
    emit orderChanged();
}

void TrayModel::commitOrder()
{
    QStringList merged = appIds();
    merged.removeDuplicates();
    // Closed apps aren't on screen: keep each one right after the neighbour it followed.
    int after = -1;
    for (const QString &id : std::as_const(savedOrder)) {
        const int at = merged.indexOf(id);
        if (at >= 0)
            after = at;
        else
            merged.insert(++after, id);
    }
    setOrder(merged);
}

// Saved apps first, in saved order; everything else keeps its arrival order behind them.
void TrayModel::applyOrder()
{
    const auto rank = [this](const TrayItem *item) {
        const int at = savedOrder.indexOf(item->appId);
        return at < 0 ? savedOrder.size() : at;
    };
    for (int i = 1; i < items.size(); ++i) {
        int to = i;
        while (to > 0 && rank(items[to - 1]) > rank(items[i]))
            --to;
        move(i, to);
    }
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
    case AppIdRole: return item->appId;
    }
    return {};
}

QHash<int, QByteArray> TrayModel::roleNames() const
{
    return {{IconRole, "iconSource"}, {LabelRole, "label"}, {DetailRole, "detail"}, {AppIdRole, "appId"}};
}

void TrayModel::activate(int row, int x, int y, QWindow *parent, const QString &extra)
{
    if (row < 0 || row >= items.size())
        return;
    TrayItem *item = items[row];
    if (item->menuOnly) {
        showMenu(row, x, y, parent, extra);
        return;
    }
    auto msg = QDBusMessage::createMethodCall(item->service, item->path, ITEM, "Activate");
    msg << x << y;
    QPointer<TrayItem> guard(item);
    QPointer<QWindow> window(parent);
    asyncCall(this, msg, [this, guard, window, x, y, extra](const QDBusMessage &reply) {
        // Some apps only offer a menu and have no Activate at all.
        if (reply.type() == QDBusMessage::ErrorMessage && guard)
            showMenu(items.indexOf(guard), x, y, window, extra);
    });
}

void TrayModel::showMenu(int row, int x, int y, QWindow *parent, const QString &extra)
{
    if (row < 0 || row >= items.size() || !qobject_cast<QApplication *>(qApp))
        return;
    TrayItem *item = items[row];
    const QString service = item->service, path = item->menuPath;
    if (path.isEmpty() || path == QLatin1String("/NO_DBUSMENU")) {
        item->call("ContextMenu", x, y); // the app draws its own
        return;
    }
    auto about = QDBusMessage::createMethodCall(service, path, MENU, "AboutToShow");
    about << 0;
    QDBusConnection::sessionBus().asyncCall(about);

    auto get = QDBusMessage::createMethodCall(service, path, MENU, "GetLayout");
    get << 0 << -1 << QStringList();
    QPointer<QWindow> window(parent);
    asyncCall(this, get, [this, service, path, window, x, y, extra, appId = item->appId](const QDBusMessage &reply) {
        auto *menu = new QMenu;
        menu->setAttribute(Qt::WA_DeleteOnClose);
        if (reply.type() == QDBusMessage::ErrorMessage || reply.arguments().size() < 2)
            qWarning() << "tray: menu failed:" << reply.errorMessage();
        else
            fillMenu(menu, reply.arguments().at(1).value<QDBusArgument>(), service, path, 0);
        if (!extra.isEmpty()) {
            menu->addSeparator();
            connect(menu->addAction(extra), &QAction::triggered, this,
                    [this, appId] { emit extraTriggered(appId); });
        }
        if (menu->isEmpty()) {
            delete menu;
            return;
        }
        if (window) { // Wayland needs to know which window the popup belongs to
            menu->winId();
            menu->windowHandle()->setTransientParent(window);
        }
        menu->popup(QPoint(x, y));
    });
}

void TrayModel::secondaryActivate(int row, int x, int y)
{
    if (row >= 0 && row < items.size())
        items[row]->call("SecondaryActivate", x, y);
}

void TrayModel::scroll(int row, int delta, bool horizontal)
{
    if (row < 0 || row >= items.size() || !delta)
        return;
    auto msg = QDBusMessage::createMethodCall(items[row]->service, items[row]->path, ITEM, "Scroll");
    msg << delta << (horizontal ? QStringLiteral("horizontal") : QStringLiteral("vertical"));
    QDBusConnection::sessionBus().asyncCall(msg);
}
