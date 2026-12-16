// SPDX-License-Identifier: MIT
// Runs from login (--watch): shows the screen saver when the computer has been idle long enough.
#pragma once

#include "settings.h"

#include <QObject>
#include <QTimer>

class QLocalServer;
class SaverSession;

class Watcher : public QObject
{
    Q_OBJECT
public:
    explicit Watcher(QObject *parent = nullptr);

    // Replaces a watcher that is already running (it is told to quit), then starts watching
    bool start();
    // Tells a running watcher to quit; false if none was running
    static bool stopRunning();

private Q_SLOTS:
    void lockChanged(bool locked);

private:
    void idleReached();
    void tryShow();
    void resumed();
    static bool screenLocked();
    static bool screenKeptOn();

    Settings m_settings;
    QLocalServer *m_server = nullptr;
    SaverSession *m_session = nullptr;
    QTimer m_retry;           // something kept the screen on: look again while still idle
    int m_timeoutId = -1;
};

QString watcherServerName();
