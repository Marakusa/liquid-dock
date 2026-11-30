// SPDX-License-Identifier: GPL-2.0-or-later
#include <QDir>
#include <QApplication>
#include <QLockFile>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QStandardPaths>

#include <cstdio>

int main(int argc, char *argv[])
{
    // Let the dock tell Qt where its layer-shell window really is (see syncLayerShellPosition),
    // so menus open at the pointer. Without this, Qt Wayland pins top-level windows to the
    // screen's top-left corner.
    qputenv("QT_WAYLAND_DISABLE_FIXED_POSITIONS", "1");

    // QApplication (not QGuiApplication) so menus are real QMenus and Qt Quick Controls'
    // KDE style can draw with the user's widget style.
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("liquid-dock"));
    app.setOrganizationName(QStringLiteral("liquid-dock"));
    app.setApplicationDisplayName(QStringLiteral("Liquid Dock"));
    // Layer-shell surfaces have no app id: KWin names the window after the executable
    // ("liquid-dock"), which is what the liquidglass effect matches (MatchDockClass).
    app.setDesktopFileName(QStringLiteral("org.kde.liquiddock"));
    app.setQuitOnLastWindowClosed(false);

    // One dock per Wayland display: autostart plus a manual launch shouldn't stack two docks,
    // while a nested test session can still run its own.
    const QString display = qEnvironmentVariable("WAYLAND_DISPLAY", QStringLiteral("wayland-0")).replace(QLatin1Char('/'), QLatin1Char('_'));
    QLockFile lock(QDir(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation))
                       .filePath(QStringLiteral("liquid-dock-%1.lock").arg(display)));
    lock.setStaleLockTime(0);
    if (!lock.tryLock()) {
        std::fprintf(stderr, "liquid-dock is already running on %s\n", qPrintable(display));
        return 0;
    }

    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
    }

    QQmlApplicationEngine engine;
    engine.loadFromModule("org.kde.liquiddock", "Main");
    if (engine.rootObjects().isEmpty()) {
        return 1; // The error is already logged; don't linger without a window.
    }
    return app.exec();
}
