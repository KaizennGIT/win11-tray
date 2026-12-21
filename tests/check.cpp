// Driven by fake_tray.py: left-clicks the fake icon, opens its menu, picks the first entry.
#include "tray.h"
#include <QApplication>
#include <QMenu>
#include <QTimer>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    TrayModel tray;
    QTimer::singleShot(500, &app, [&] {
        tray.activate(0, 3, 4, nullptr);
        tray.showMenu(0, 0, 0, nullptr);
    });
    QTimer::singleShot(1500, &app, [&] {
        auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
        const auto actions = menu ? menu->actions() : QList<QAction *>();
        if (actions.size() != 3 || actions[0]->text() != "&Quit" || !actions[1]->isSeparator()
            || !actions[2]->menu() || actions[2]->menu()->actions().size() != 1) {
            app.exit(1);
            return;
        }
        actions[0]->trigger();
        QTimer::singleShot(300, &app, &QApplication::quit);
    });
    return app.exec();
}
