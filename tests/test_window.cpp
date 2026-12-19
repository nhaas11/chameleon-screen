// SPDX-License-Identifier: MIT
// The settings window's backend, and that the Kirigami window loads with a live preview.
#include "../src/settingswindow.h"

#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTimer>
#include <cstdio>

static int failures = 0;
#define CHECK(condition) do { if (!(condition)) { std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); ++failures; } } while (0)

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    qputenv("QT_QUICK_CONTROLS_STYLE", "org.kde.desktop");
    QApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);

    Settings saved;
    saved.saver = QStringLiteral("gecko");
    saved.geckoSize = 130;                  // not in the list: shown as the nearest, Large
    SettingsBackend backend(saved);
    CHECK(backend.geckoIndex() == 2);
    CHECK(!backend.dirty());                // showing the nearest size isn't a change
    CHECK(backend.saverIndex() == 1);
    CHECK(backend.saverQml() == QLatin1String("qrc:/qml/Gecko.qml"));

    QSignalSpy restarts(&backend, &SettingsBackend::previewChanged);
    backend.setSaver(QStringLiteral("no-such-saver"));
    CHECK(backend.saver() == QLatin1String("gecko") && restarts.count() == 0);
    backend.setSaver(QStringLiteral("message"));
    CHECK(backend.dirty() && restarts.count() == 1);
    backend.setMessage(QStringLiteral("   "));
    CHECK(backend.message() == QLatin1String("Chameleon"));
    backend.setMessage(QStringLiteral("  Hello   there "));
    CHECK(backend.current().message == QLatin1String("Hello there"));
    backend.setMinutes(100000);
    CHECK(backend.minutes() == Settings::MaxMinutes);
    backend.setEnabled(true);
    CHECK(backend.current().enabled);
    restarts.clear();
    backend.setMinutes(5);                  // timing doesn't restart the preview
    CHECK(restarts.count() == 0);
    backend.setPhotoFolder(QStandardPaths::writableLocation(QStandardPaths::PicturesLocation));
    CHECK(backend.current().photoFolder.isEmpty());   // the Pictures folder is the default, saved as empty
    backend.setPhotoFolder(QStringLiteral("/tmp/pictures"));
    CHECK(backend.current().photoFolder == QLatin1String("/tmp/pictures") && restarts.count() == 1);

    // The window loads (where Kirigami is installed), with the chosen saver running in the preview
    QQmlApplicationEngine engine;
    if (showSettingsWindow(engine, backend)) {
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        CHECK(window && window->title() == QLatin1String("Chameleon Screen"));
        auto *preview = window ? window->findChild<QObject *>(QStringLiteral("preview")) : nullptr;
        CHECK(preview && preview->property("status").toInt() == 1);    // Loader.Ready
        backend.setSaver(QStringLiteral("clock"));
        CHECK(preview && preview->property("source").toUrl() == QUrl(QStringLiteral("qrc:/qml/Clock.qml")));
        CHECK(preview && preview->property("item").value<QQuickItem *>() != nullptr);
    } else {
        std::puts("window: Kirigami isn't installed, window not checked");
    }

    if (failures == 0) {
        std::puts("window: all checks passed");
    }
    return failures == 0 ? 0 : 1;
}
