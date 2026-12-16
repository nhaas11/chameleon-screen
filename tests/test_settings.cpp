// SPDX-License-Identifier: MIT
#include "../src/settings.h"

#include <QCoreApplication>
#include <QFile>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <cstdio>

static int failures = 0;
#define CHECK(condition) do { if (!(condition)) { std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); ++failures; } } while (0)

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);
    QTemporaryDir dir;
    const QString file = dir.filePath(QStringLiteral("settings.ini"));

    // Defaults: off, Aurora, 3 minutes, the Pictures folder
    const Settings defaults = Settings::load(file);
    CHECK(!defaults.enabled);
    CHECK(defaults.saver == QLatin1String("aurora"));
    CHECK(defaults.minutes == 3);
    CHECK(defaults.photoFolderOrDefault() == QStandardPaths::writableLocation(QStandardPaths::PicturesLocation));

    // A round trip keeps everything
    Settings settings;
    settings.enabled = true;
    settings.saver = QStringLiteral("photos");
    settings.minutes = 12;
    settings.photoFolder = QStringLiteral("/tmp/pictures");
    CHECK(settings.save(file));
    const Settings loaded = Settings::load(file);
    CHECK(loaded.enabled && loaded.saver == QLatin1String("photos") && loaded.minutes == 12);
    CHECK(loaded.photoFolderOrDefault() == QLatin1String("/tmp/pictures"));

    // Message: default text and colours; a round trip keeps them; bad colours and empty text fall back
    CHECK(defaults.message == QLatin1String("Chameleon"));
    CHECK(defaults.backgroundColor == QLatin1String("#0c2d2f") && defaults.textColor == QLatin1String("#9be7c4"));
    {
        Settings message;
        message.message = QStringLiteral("  Hello   there  ");
        message.backgroundColor = QStringLiteral("#112233");
        message.textColor = QStringLiteral("#AABBCC");
        CHECK(message.save(file));
        const Settings back = Settings::load(file);
        CHECK(back.message == QLatin1String("Hello there"));
        CHECK(back.backgroundColor == QLatin1String("#112233") && back.textColor == QLatin1String("#aabbcc"));
        QSettings ini(file, QSettings::IniFormat);
        ini.setValue(QStringLiteral("message"), QStringLiteral("   "));
        ini.setValue(QStringLiteral("backgroundColor"), QStringLiteral("red; rm -rf"));
        ini.setValue(QStringLiteral("textColor"), QStringLiteral("#12345"));
        ini.sync();
        const Settings bad = Settings::load(file);
        CHECK(bad.message == QLatin1String("Chameleon"));
        CHECK(bad.backgroundColor == QLatin1String("#0c2d2f") && bad.textColor == QLatin1String("#9be7c4"));
    }
    CHECK(settings.save(file));

    // Gecko size: normal by default, kept, and clamped to 50-300 %
    CHECK(defaults.geckoSize == 100);
    {
        Settings big;
        big.geckoSize = 220;
        CHECK(big.save(file));
        CHECK(Settings::load(file).geckoSize == 220);
        QSettings ini(file, QSettings::IniFormat);
        ini.setValue(QStringLiteral("geckoSize"), 5000);
        ini.sync();
        CHECK(Settings::load(file).geckoSize == Settings::MaxGeckoSize);
    }
    CHECK(settings.save(file));

    // Out-of-range minutes are clamped; an unknown saver falls back to Aurora
    {
        QSettings ini(file, QSettings::IniFormat);
        ini.setValue(QStringLiteral("minutes"), 0);
        ini.setValue(QStringLiteral("saver"), QStringLiteral("no-such-saver"));
    }
    const Settings odd = Settings::load(file);
    CHECK(odd.minutes == Settings::MinMinutes);
    CHECK(odd.saver == QLatin1String("aurora"));

    // Every saver has a name, a description and its QML in the resources
    CHECK(savers().size() == 5);
    CHECK(saverById(QStringLiteral("gecko")) != nullptr);
    CHECK(saverById(QStringLiteral("message")) != nullptr);
    for (const Saver &saver : savers()) {
        CHECK(!saver.name.isEmpty() && !saver.description.isEmpty());
        CHECK(saver.qml.startsWith(QLatin1String("qrc:/qml/")));
    }

    // The login entry is written and removed (in Qt's test-mode config folder)
    CHECK(setAutostart(true, QStringLiteral("/usr/bin/chameleon-screen")));
    QFile entry(autostartPath());
    CHECK(entry.open(QIODevice::ReadOnly) && entry.readAll().contains("Exec=/usr/bin/chameleon-screen --watch"));
    entry.close();
    CHECK(setAutostart(false, QString()));
    CHECK(!QFile::exists(autostartPath()));

    if (failures == 0) {
        std::puts("settings: all checks passed");
    }
    return failures == 0 ? 0 : 1;
}
