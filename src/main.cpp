// SPDX-License-Identifier: MIT
// Chameleon Screen: screen savers for KDE Plasma.
//   chameleon-screen               the settings window
//   chameleon-screen --watch       started at login: shows the screen saver when the computer is idle
//   chameleon-screen --preview ID  shows one screen saver now, full screen (aurora, clock, photos)
#include "session.h"
#include "settings.h"
#include "settingswindow.h"
#include "watcher.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>
#include <QTimer>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Chameleon Screen"));
    app.setApplicationVersion(QStringLiteral(CHAMELEON_SCREEN_VERSION));
    app.setOrganizationName(QStringLiteral("Gumshoe.Tech"));
    app.setDesktopFileName(QStringLiteral("chameleon-screen"));
    app.setWindowIcon(QIcon::fromTheme(QStringLiteral("chameleon-screen"),
                                       QIcon::fromTheme(QStringLiteral("preferences-desktop-screensaver"))));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Screen savers for KDE Plasma."));
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption watchOption(QStringLiteral("watch"),
        QStringLiteral("Show the screen saver whenever the computer is idle (started at login)."));
    const QCommandLineOption previewOption(QStringLiteral("preview"),
        QStringLiteral("Show a screen saver now, full screen: aurora, clock or photos."), QStringLiteral("saver"));
    parser.addOption(watchOption);
    parser.addOption(previewOption);
    parser.process(app);

    // For automated tests: quit normally after a delay
    const int quitAfter = qEnvironmentVariableIntValue("CHAMELEON_SCREEN_QUIT_AFTER");
    if (quitAfter > 0) {
        QTimer::singleShot(quitAfter, &app, &QApplication::quit);
    }

    if (parser.isSet(watchOption)) {
        app.setQuitOnLastWindowClosed(false);    // the saver's windows come and go
        Watcher watcher;
        if (!watcher.start()) {
            return 0;
        }
        return app.exec();
    }

    if (parser.isSet(previewOption)) {
        Settings settings = Settings::load();
        const QString id = parser.value(previewOption);
        if (!saverById(id)) {
            qWarning("No screen saver called %s", qPrintable(id));
            return 1;
        }
        settings.saver = id;
        SaverSession session(settings);
        QObject::connect(&session, &SaverSession::closed, &app, &QApplication::quit, Qt::QueuedConnection);
        session.show();
        return app.exec();
    }

    SettingsWindow window;
    window.show();
    return app.exec();
}
