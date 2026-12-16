// SPDX-License-Identifier: MIT
#include "watcher.h"
#include "session.h"

#include <KIdleTime>

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#include <QLocalServer>
#include <QLocalSocket>

#include <unistd.h>

namespace {
// PowerDevil's inhibition type for "keep the screen on" (videos, presentations, games through SDL)
constexpr uint ChangeScreenSettings = 4;
}

QString watcherServerName()
{
    return QStringLiteral("chameleon-screen-watcher-%1").arg(getuid());
}

Watcher::Watcher(QObject *parent)
    : QObject(parent)
{
    m_retry.setInterval(30 * 1000);
    connect(&m_retry, &QTimer::timeout, this, &Watcher::tryShow);
}

bool Watcher::stopRunning()
{
    QLocalSocket socket;
    socket.connectToServer(watcherServerName());
    if (!socket.waitForConnected(1000)) {
        return false;
    }
    socket.write("quit\n");
    socket.waitForBytesWritten(1000);
    // The old watcher quits and closes the connection
    if (socket.state() != QLocalSocket::UnconnectedState) {
        socket.waitForDisconnected(3000);
    }
    return true;
}

bool Watcher::start()
{
    stopRunning();
    QLocalServer::removeServer(watcherServerName());
    m_server = new QLocalServer(this);
    m_server->setSocketOptions(QLocalServer::UserAccessOption);
    if (!m_server->listen(watcherServerName())) {
        qWarning("Chameleon Screen: can't listen on %s: %s", qPrintable(watcherServerName()),
                 qPrintable(m_server->errorString()));
        return false;
    }
    connect(m_server, &QLocalServer::newConnection, this, [this] {
        while (QLocalSocket *socket = m_server->nextPendingConnection()) {
            connect(socket, &QLocalSocket::readyRead, this, [socket] {
                if (socket->readAll().startsWith("quit")) {
                    QCoreApplication::quit();
                }
            });
            connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
        }
    });

    m_settings = Settings::load();
    if (!m_settings.enabled) {
        qInfo("Chameleon Screen is turned off in its settings; the watcher stops.");
        return false;
    }
    m_session = new SaverSession(m_settings, this);
    connect(m_session, &SaverSession::closed, this, [this] { m_retry.stop(); });

    KIdleTime *idle = KIdleTime::instance();
    m_timeoutId = idle->addIdleTimeout(m_settings.minutes * 60 * 1000);
    connect(idle, &KIdleTime::timeoutReached, this, [this](int id) {
        if (id == m_timeoutId) {
            idleReached();
        }
    });
    connect(idle, &KIdleTime::resumingFromIdle, this, &Watcher::resumed);

    QDBusConnection::sessionBus().connect(QStringLiteral("org.freedesktop.ScreenSaver"),
                                          QStringLiteral("/ScreenSaver"),
                                          QStringLiteral("org.freedesktop.ScreenSaver"),
                                          QStringLiteral("ActiveChanged"), this, SLOT(lockChanged(bool)));
    qInfo("Chameleon Screen: showing \"%s\" after %d minutes idle", qPrintable(m_settings.saver), m_settings.minutes);
    return true;
}

void Watcher::idleReached()
{
    // Any input from now on (even with the saver not focused) ends this idle period
    KIdleTime::instance()->catchNextResumeEvent();
    tryShow();
}

void Watcher::tryShow()
{
    if (m_session->isShowing()) {
        return;
    }
    if (screenLocked()) {
        m_retry.stop();
        return;
    }
    if (screenKeptOn()) {
        m_retry.start();       // look again in a while, for as long as the computer stays idle
        return;
    }
    m_retry.stop();
    m_session->show();
}

void Watcher::resumed()
{
    m_retry.stop();
    m_session->close();
}

void Watcher::lockChanged(bool locked)
{
    // The lock screen covers everything: stop animating behind it
    if (locked) {
        m_retry.stop();
        m_session->close();
    }
}

bool Watcher::screenLocked()
{
    QDBusInterface screenSaver(QStringLiteral("org.freedesktop.ScreenSaver"), QStringLiteral("/ScreenSaver"),
                               QStringLiteral("org.freedesktop.ScreenSaver"));
    const QDBusReply<bool> reply = screenSaver.call(QStringLiteral("GetActive"));
    return reply.isValid() && reply.value();
}

bool Watcher::screenKeptOn()
{
    QDBusInterface policy(QStringLiteral("org.kde.Solid.PowerManagement"),
                          QStringLiteral("/org/kde/Solid/PowerManagement/PolicyAgent"),
                          QStringLiteral("org.kde.Solid.PowerManagement.PolicyAgent"));
    const QDBusReply<bool> reply = policy.call(QStringLiteral("HasInhibition"), ChangeScreenSettings);
    return reply.isValid() && reply.value();
}
