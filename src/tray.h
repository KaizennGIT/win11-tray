#pragma once
#include <QAbstractListModel>
#include <QDBusServiceWatcher>
#include <QVariant>
#include <QWindow>
#include <qqmlregistration.h>

// One app's tray icon (a StatusNotifierItem on D-Bus).
class TrayItem : public QObject {
    Q_OBJECT
public:
    TrayItem(const QString &id, QObject *parent);
    const QString id;            // string the watcher gave us
    QString service, path;
    QVariant icon;               // icon name, file path or QImage
    QString label, detail, menuPath, appId;
    QString placedId;            // appId the row was last sorted by
    bool menuOnly = false;
    void call(const QString &method, int x, int y);
public slots:
    void refresh();
signals:
    void changed();
};

class TrayModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QStringList order READ order WRITE setOrder NOTIFY orderChanged)
    Q_PROPERTY(QStringList appIds READ appIds NOTIFY appIdsChanged) // running apps only
public:
    enum Role { IconRole = Qt::UserRole + 1, LabelRole, DetailRole, AppIdRole };
    explicit TrayModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    Q_INVOKABLE void activate(int row, int x, int y, QWindow *parent, const QString &extra = {});
    Q_INVOKABLE void showMenu(int row, int x, int y, QWindow *parent, const QString &extra = {});
    Q_INVOKABLE void secondaryActivate(int row, int x, int y);
    Q_INVOKABLE void scroll(int row, int delta, bool horizontal);
    Q_INVOKABLE void move(int from, int to);
    Q_INVOKABLE int rowOf(const QString &appId) const;
    Q_INVOKABLE void commitOrder(); // call after a drag: remember what's on screen
    QStringList order() const { return savedOrder; }
    void setOrder(const QStringList &order);
    QStringList appIds() const;
signals:
    void orderChanged();
    void appIdsChanged();
    void extraTriggered(const QString &appId); // our own menu entry was picked
private slots:
    void add(const QString &id);
    void remove(const QString &id);
private:
    void connectToWatcher();
    void clear();
    void applyOrder();
    QStringList savedOrder;
    QList<TrayItem *> items;
    QString hostName;
    QDBusServiceWatcher watcher;
};
