// SPDX-License-Identifier: MIT
// Chameleon Screen's settings and the list of screen savers. No windows here: the tests use it too.
#pragma once

#include <QList>
#include <QString>

struct Saver {
    QString id;           // saved in the settings file
    QString name;
    QString description;
    QString qml;          // the saver itself, in the program's resources
};

// The built-in screen savers, in the order the settings window lists them
const QList<Saver> &savers();
const Saver *saverById(const QString &id);

struct Settings {
    static constexpr int MinMinutes = 1;
    static constexpr int MaxMinutes = 240;

    bool enabled = false;         // the watcher starts at login and shows the saver when idle
    QString saver = QStringLiteral("aurora");
    int minutes = 3;              // idle time before the saver starts
    QString photoFolder;          // Photo Frame's pictures; empty: the user's Pictures folder
    QString message = QStringLiteral("Chameleon");        // Message's text
    QString backgroundColor = QStringLiteral("#0c2d2f");  // Message's colours, #rrggbb
    QString textColor = QStringLiteral("#9be7c4");

    static constexpr int MaxMessageLength = 200;

    int geckoSize = 100;          // Gecko's size in percent of normal
    static constexpr int MinGeckoSize = 50;
    static constexpr int MaxGeckoSize = 300;

    static QString path();        // ~/.config/chameleon-screen/settings.ini
    static Settings load(const QString &file = path());
    bool save(const QString &file = path()) const;

    QString photoFolderOrDefault() const;
};

// Plasma's screen locking: minutes of idle before the lock screen, or -1 when it doesn't lock by itself
int plasmaLockMinutes();

// The login autostart entry that runs the watcher
QString autostartPath();
bool setAutostart(bool on, const QString &program);
