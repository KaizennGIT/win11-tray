// Driven by fake_tray.py: left-clicks the fake icon, opens its menu, picks the first entry.
#include "tray.h"
#include <QApplication>
#include <QMenu>
#include <QTimer>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    TrayModel tray;
    QString picked;
    QObject::connect(&tray, &TrayModel::extraTriggered, [&](const QString &id) { picked = id; });
    QTimer::singleShot(500, &app, [&] {
        tray.activate(0, 3, 4, nullptr);
        tray.scroll(0, -120, false);
        tray.showMenu(0, 0, 0, nullptr, "Hide icon");
    });
    QTimer::singleShot(1500, &app, [&] {
        auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
        const auto actions = menu ? menu->actions() : QList<QAction *>();
        if (actions.size() != 5 || actions[0]->text() != "&Quit" || !actions[1]->isSeparator()
            || !actions[2]->menu() || actions[2]->menu()->actions().size() != 1) {
            app.exit(1);
            return;
        }
        actions[0]->trigger();
        actions[4]->trigger();
        if (picked != "fake") {
            app.exit(1);
            return;
        }
        // Saved order is applied, and a closed app keeps its place when a drag is saved.
        tray.setOrder({"second", "closed", "fake"});
        if (tray.appIds() != QStringList{"second", "fake"}) {
            app.exit(1);
            return;
        }
        tray.move(0, 1);
        tray.commitOrder();
        if (tray.order() != QStringList{"fake", "second", "closed"}) {
            app.exit(1);
            return;
        }
        QTimer::singleShot(300, &app, &QApplication::quit);
    });
    return app.exec();
}
