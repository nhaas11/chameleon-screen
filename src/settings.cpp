// SPDX-License-Identifier: MIT
#include "settings.h"

#include <KConfig>
#include <KConfigGroup>

#include <QDir>
#include <QRegularExpression>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>

const QList<Saver> &savers()
{
    static const QList<Saver> list = {
        {QStringLiteral("aurora"), QStringLiteral("Aurora"),
         QStringLiteral("Soft ribbons and glows of colour that drift and slowly change hue."),
         QStringLiteral("qrc:/qml/Aurora.qml")},
        {QStringLiteral("gecko"), QStringLiteral("Gecko"),
         QStringLiteral("Two green eyes blink open in the dark and a little gecko comes out: it climbs, chases a firefly, "
                        "hangs upside down or just sits and stares, then slips away until it shows up somewhere else."),
         QStringLiteral("qrc:/qml/Gecko.qml")},
        {QStringLiteral("clock"), QStringLiteral("Drifting Clock"),
         QStringLiteral("A large clock and date that glide slowly around the screen, so nothing stays in one place."),
         QStringLiteral("qrc:/qml/Clock.qml")},
        {QStringLiteral("message"), QStringLiteral("Message"),
         QStringLiteral("Your own text gliding across the screen, a new height each time, on the background colour you choose."),
         QStringLiteral("qrc:/qml/Message.qml")},
        {QStringLiteral("photos"), QStringLiteral("Photo Frame"),
         QStringLiteral("Your pictures from a folder, one after another, with a slow zoom and cross-fade."),
         QStringLiteral("qrc:/qml/Photos.qml")},
    };
    return list;
}

const Saver *saverById(const QString &id)
{
    for (const Saver &saver : savers()) {
        if (saver.id == id) {
            return &saver;
        }
    }
    return nullptr;
}

QString Settings::path()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
        + QStringLiteral("/chameleon-screen/settings.ini");
}

Settings Settings::load(const QString &file)
{
    Settings settings;
    QSettings ini(file, QSettings::IniFormat);
    settings.enabled = ini.value(QStringLiteral("enabled"), settings.enabled).toBool();
    const QString saver = ini.value(QStringLiteral("saver"), settings.saver).toString();
    if (saverById(saver)) {
        settings.saver = saver;
    }
    settings.minutes = qBound(MinMinutes, ini.value(QStringLiteral("minutes"), settings.minutes).toInt(), MaxMinutes);
    settings.photoFolder = ini.value(QStringLiteral("photoFolder")).toString();
    const QString message = ini.value(QStringLiteral("message")).toString().simplified();
    if (!message.isEmpty()) {
        settings.message = message.left(MaxMessageLength);
    }
    // Only #rrggbb colours are kept; anything else keeps the default
    static const QRegularExpression rgb(QStringLiteral("^#[0-9a-fA-F]{6}$"));
    const QString background = ini.value(QStringLiteral("backgroundColor")).toString();
    if (rgb.match(background).hasMatch()) {
        settings.backgroundColor = background.toLower();
    }
    settings.geckoSize = qBound(MinGeckoSize, ini.value(QStringLiteral("geckoSize"), settings.geckoSize).toInt(), MaxGeckoSize);
    const QString text = ini.value(QStringLiteral("textColor")).toString();
    if (rgb.match(text).hasMatch()) {
        settings.textColor = text.toLower();
    }
    return settings;
}

bool Settings::save(const QString &file) const
{
    QDir().mkpath(QFileInfo(file).absolutePath());
    QSettings ini(file, QSettings::IniFormat);
    ini.setValue(QStringLiteral("enabled"), enabled);
    ini.setValue(QStringLiteral("saver"), saver);
    ini.setValue(QStringLiteral("minutes"), qBound(MinMinutes, minutes, MaxMinutes));
    ini.setValue(QStringLiteral("photoFolder"), photoFolder);
    ini.setValue(QStringLiteral("message"), message.simplified().left(MaxMessageLength));
    ini.setValue(QStringLiteral("backgroundColor"), backgroundColor);
    ini.setValue(QStringLiteral("textColor"), textColor);
    ini.setValue(QStringLiteral("geckoSize"), qBound(MinGeckoSize, geckoSize, MaxGeckoSize));
    ini.sync();
    return ini.status() == QSettings::NoError;
}

QString Settings::photoFolderOrDefault() const
{
    return photoFolder.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::PicturesLocation) : photoFolder;
}

int plasmaLockMinutes()
{
    // System Settings > Screen Locking: "Lock automatically after" (kscreenlockerrc, defaults: on, 5 minutes)
    const KConfig config(QStringLiteral("kscreenlockerrc"));
    const KConfigGroup daemon = config.group(QStringLiteral("Daemon"));
    if (!daemon.readEntry("Autolock", true)) {
        return -1;
    }
    return daemon.readEntry("Timeout", 5);
}

QString autostartPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
        + QStringLiteral("/autostart/chameleon-screen-watcher.desktop");
}

bool setAutostart(bool on, const QString &program)
{
    const QString path = autostartPath();
    if (!on) {
        return !QFile::exists(path) || QFile::remove(path);
    }
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    file.write(QStringLiteral(
        "[Desktop Entry]\n"
        "Type=Application\n"
        "Name=Chameleon Screen\n"
        "Comment=Shows your screen saver when the computer is idle\n"
        "Exec=%1 --watch\n"
        "Icon=chameleon-screen\n"
        "Terminal=false\n"
        "NoDisplay=true\n"
        "X-KDE-autostart-phase=2\n").arg(program).toUtf8());
    return file.commit();
}
