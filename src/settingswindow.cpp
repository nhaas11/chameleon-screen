// SPDX-License-Identifier: MIT
#include "settingswindow.h"
#include "session.h"
#include "watcher.h"

#include <QColorDialog>
#include <QCoreApplication>
#include <QFileDialog>
#include <QProcess>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QStandardPaths>
#include <QUrl>

namespace {
struct GeckoSize {
    const char *name;
    int percent;
};
constexpr GeckoSize GeckoSizes[] = {{"Small", 70}, {"Normal", 100}, {"Large", 150}, {"Extra Large", 220}};
constexpr int GeckoSizeCount = int(std::size(GeckoSizes));
}

SettingsBackend::SettingsBackend(const Settings &settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_saved(settings)
    , m_lockMinutes(plasmaLockMinutes())
{
    if (!saverById(m_settings.saver)) {
        m_settings.saver = savers().constFirst().id;
    }
    // Show the saved Gecko size as the nearest one in the list, as the window offers only those
    m_settings.geckoSize = GeckoSizes[geckoIndex()].percent;
    m_saved = m_settings;
}

SettingsBackend::~SettingsBackend() = default;

void SettingsBackend::setPreviewContext(QQmlContext *context)
{
    m_context = context;
    setSaverContext(m_context, m_settings, true);
}

QString SettingsBackend::appName() const
{
    return QStringLiteral("Chameleon Screen");
}

QString SettingsBackend::version() const
{
    return QStringLiteral(CHAMELEON_SCREEN_VERSION);
}

QVariantList SettingsBackend::saverList() const
{
    QVariantList list;
    for (const Saver &saver : savers()) {
        list << QVariantMap{{QStringLiteral("id"), saver.id}, {QStringLiteral("name"), saver.name},
                            {QStringLiteral("description"), saver.description}};
    }
    return list;
}

QVariantList SettingsBackend::geckoSizes() const
{
    QVariantList list;
    for (const GeckoSize &size : GeckoSizes) {
        list << QString::fromLatin1(size.name);
    }
    return list;
}

void SettingsBackend::update(bool restartPreview)
{
    if (m_context) {
        setSaverContext(m_context, m_settings, true);
    }
    Q_EMIT changed();
    if (restartPreview) {
        Q_EMIT previewChanged();
    }
}

void SettingsBackend::setSaver(const QString &id)
{
    if (id == m_settings.saver || !saverById(id)) {
        return;
    }
    m_settings.saver = id;
    update(true);
}

int SettingsBackend::saverIndex() const
{
    for (int i = 0; i < savers().size(); ++i) {
        if (savers().at(i).id == m_settings.saver) {
            return i;
        }
    }
    return 0;
}

QString SettingsBackend::saverQml() const
{
    const Saver *saver = saverById(m_settings.saver);
    return saver ? saver->qml : QString();
}

QString SettingsBackend::saverDescription() const
{
    const Saver *saver = saverById(m_settings.saver);
    return saver ? saver->description : QString();
}

void SettingsBackend::setEnabled(bool on)
{
    if (on != m_settings.enabled) {
        m_settings.enabled = on;
        update(false);
    }
}

void SettingsBackend::setMinutes(int minutes)
{
    minutes = qBound(int(Settings::MinMinutes), minutes, int(Settings::MaxMinutes));
    if (minutes != m_settings.minutes) {
        m_settings.minutes = minutes;
        update(false);
    }
}

void SettingsBackend::setPhotoFolder(const QString &folder)
{
    const QString trimmed = folder.trimmed();
    const QString pictures = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    const QString value = trimmed == pictures ? QString() : trimmed;
    if (value != m_settings.photoFolder) {
        m_settings.photoFolder = value;
        update(true);    // Photo Frame rereads its folder
    }
}

void SettingsBackend::setMessage(const QString &text)
{
    QString value = text.simplified().left(Settings::MaxMessageLength);
    if (value.isEmpty()) {
        value = QStringLiteral("Chameleon");
    }
    if (value != m_settings.message) {
        m_settings.message = value;
        update(true);
    }
}

int SettingsBackend::geckoIndex() const
{
    int nearest = 1;
    for (int i = 0; i < GeckoSizeCount; ++i) {
        if (qAbs(GeckoSizes[i].percent - m_settings.geckoSize) < qAbs(GeckoSizes[nearest].percent - m_settings.geckoSize)) {
            nearest = i;
        }
    }
    return nearest;
}

void SettingsBackend::setGeckoIndex(int index)
{
    if (index < 0 || index >= GeckoSizeCount || GeckoSizes[index].percent == m_settings.geckoSize) {
        return;
    }
    m_settings.geckoSize = GeckoSizes[index].percent;
    update(true);
}

bool SettingsBackend::dirty() const
{
    const Settings &a = m_settings;
    const Settings &b = m_saved;
    return a.enabled != b.enabled || a.saver != b.saver || a.minutes != b.minutes || a.photoFolder != b.photoFolder
        || a.message != b.message || a.backgroundColor != b.backgroundColor || a.textColor != b.textColor
        || a.geckoSize != b.geckoSize;
}

Settings SettingsBackend::current() const
{
    return m_settings;
}

void SettingsBackend::chooseFolder()
{
    const QString folder = QFileDialog::getExistingDirectory(nullptr, QStringLiteral("Folder with Pictures"), photoFolder());
    if (!folder.isEmpty()) {
        setPhotoFolder(folder);
    }
}

void SettingsBackend::chooseColor(const QString &which)
{
    const bool background = which == QLatin1String("background");
    QString &color = background ? m_settings.backgroundColor : m_settings.textColor;
    const QColor chosen = QColorDialog::getColor(QColor(color), nullptr,
                                                 background ? QStringLiteral("Background Colour") : QStringLiteral("Text Colour"));
    if (chosen.isValid() && chosen.name() != color) {
        color = chosen.name();
        update(true);
    }
}

void SettingsBackend::previewFullScreen()
{
    // Uses the choices in the window, saved or not; any key, click or mouse movement ends it
    delete m_fullPreview;
    m_fullPreview = new SaverSession(m_settings, this);
    m_fullPreview->show();
}

void SettingsBackend::openLockSettings()
{
    QProcess::startDetached(QStringLiteral("systemsettings"), {QStringLiteral("kcm_screenlocker")});
}

void SettingsBackend::refreshLock()
{
    const int lock = plasmaLockMinutes();
    if (lock != m_lockMinutes) {
        m_lockMinutes = lock;
        Q_EMIT lockMinutesChanged();
    }
}

bool SettingsBackend::apply()
{
    if (!m_settings.save()) {
        Q_EMIT notice(QStringLiteral("The settings couldn't be saved to %1.").arg(Settings::path()), QStringLiteral("error"));
        return false;
    }
    m_saved = m_settings;
    Q_EMIT changed();
    const QString program = QCoreApplication::applicationFilePath();
    if (!setAutostart(m_settings.enabled, program)) {
        Q_EMIT notice(QStringLiteral("The login entry %1 couldn't be changed.").arg(autostartPath()), QStringLiteral("warning"));
        return false;
    }
    if (m_settings.enabled) {
        // A new watcher replaces a running one, so the new settings apply now
        QProcess::startDetached(program, {QStringLiteral("--watch")});
        Q_EMIT notice(QStringLiteral("Saved. The screen saver starts after %1 minutes without input, also after the next login.")
                          .arg(m_settings.minutes),
                      QStringLiteral("positive"));
    } else {
        Watcher::stopRunning();
        Q_EMIT notice(QStringLiteral("Saved. The screen saver is turned off."), QStringLiteral("positive"));
    }
    return true;
}

bool showSettingsWindow(QQmlApplicationEngine &engine, SettingsBackend &backend)
{
    // The savers read their values from the root context, in the preview as when they run
    backend.setPreviewContext(engine.rootContext());
    engine.setInitialProperties({{QStringLiteral("backend"), QVariant::fromValue(&backend)}});
    engine.load(QUrl(QStringLiteral("qrc:/qml/Settings.qml")));
    return !engine.rootObjects().isEmpty();
}
