// SPDX-License-Identifier: MIT
// The window from the application menu: choose a screen saver, preview it, set when it starts.
// The window itself is Kirigami QML (qml/Settings.qml); this object is what it shows and changes.
#pragma once

#include "settings.h"

#include <QObject>
#include <QVariantList>

class QQmlContext;
class QQmlApplicationEngine;
class SaverSession;

class SettingsBackend : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString appName READ appName CONSTANT)
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(QVariantList savers READ saverList CONSTANT)
    Q_PROPERTY(QVariantList geckoSizes READ geckoSizes CONSTANT)
    Q_PROPERTY(int minMinutes READ minMinutes CONSTANT)
    Q_PROPERTY(int maxMinutes READ maxMinutes CONSTANT)
    Q_PROPERTY(int maxMessageLength READ maxMessageLength CONSTANT)
    Q_PROPERTY(int lockMinutes READ lockMinutes NOTIFY lockMinutesChanged)

    Q_PROPERTY(QString saver READ saver WRITE setSaver NOTIFY changed)
    Q_PROPERTY(int saverIndex READ saverIndex NOTIFY changed)
    Q_PROPERTY(QString saverQml READ saverQml NOTIFY changed)
    Q_PROPERTY(QString saverDescription READ saverDescription NOTIFY changed)
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY changed)
    Q_PROPERTY(int minutes READ minutes WRITE setMinutes NOTIFY changed)
    Q_PROPERTY(QString photoFolder READ photoFolder WRITE setPhotoFolder NOTIFY changed)
    Q_PROPERTY(QString message READ message WRITE setMessage NOTIFY changed)
    Q_PROPERTY(QString backgroundColor READ backgroundColor NOTIFY changed)
    Q_PROPERTY(QString textColor READ textColor NOTIFY changed)
    Q_PROPERTY(int geckoIndex READ geckoIndex WRITE setGeckoIndex NOTIFY changed)
    Q_PROPERTY(bool dirty READ dirty NOTIFY changed)

public:
    explicit SettingsBackend(const Settings &settings = Settings::load(), QObject *parent = nullptr);
    ~SettingsBackend() override;

    // The values the savers read, for the preview inside the window
    void setPreviewContext(QQmlContext *context);

    QString appName() const;
    QString version() const;
    QVariantList saverList() const;
    QVariantList geckoSizes() const;
    int minMinutes() const { return Settings::MinMinutes; }
    int maxMinutes() const { return Settings::MaxMinutes; }
    int maxMessageLength() const { return Settings::MaxMessageLength; }
    int lockMinutes() const { return m_lockMinutes; }

    QString saver() const { return m_settings.saver; }
    void setSaver(const QString &id);
    int saverIndex() const;
    QString saverQml() const;
    QString saverDescription() const;
    bool enabled() const { return m_settings.enabled; }
    void setEnabled(bool on);
    int minutes() const { return m_settings.minutes; }
    void setMinutes(int minutes);
    QString photoFolder() const { return m_settings.photoFolderOrDefault(); }
    void setPhotoFolder(const QString &folder);
    QString message() const { return m_settings.message; }
    void setMessage(const QString &text);
    QString backgroundColor() const { return m_settings.backgroundColor; }
    QString textColor() const { return m_settings.textColor; }
    int geckoIndex() const;
    void setGeckoIndex(int index);
    bool dirty() const;

    // The settings as the window shows them, ready to save
    Settings current() const;

    Q_INVOKABLE void chooseFolder();
    Q_INVOKABLE void chooseColor(const QString &which);    // "background" or "text"
    Q_INVOKABLE void previewFullScreen();
    Q_INVOKABLE void openLockSettings();
    Q_INVOKABLE void refreshLock();
    Q_INVOKABLE bool apply();

Q_SIGNALS:
    void changed();
    void previewChanged();          // the preview should start afresh with the new values
    void lockMinutesChanged();
    void notice(const QString &text, const QString &kind);    // kind: positive, warning, error, information

private:
    void update(bool restartPreview);

    Settings m_settings;
    Settings m_saved;
    int m_lockMinutes = -1;
    QQmlContext *m_context = nullptr;
    SaverSession *m_fullPreview = nullptr;
};

// Loads the settings window into the engine; false when Kirigami or Kirigami Addons is missing
bool showSettingsWindow(QQmlApplicationEngine &engine, SettingsBackend &backend);
