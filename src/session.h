// SPDX-License-Identifier: MIT
// One screen saver run: a full-screen window on every monitor, closed by any key, click or mouse movement.
#pragma once

#include "settings.h"

#include <QElapsedTimer>
#include <QList>
#include <QObject>
#include <QPoint>
#include <QPointer>

class QQuickView;
class QScreen;

class SaverSession : public QObject
{
    Q_OBJECT
public:
    explicit SaverSession(const Settings &settings, QObject *parent = nullptr);
    ~SaverSession() override;

    void show();
    void close();
    bool isShowing() const { return !m_views.isEmpty(); }

Q_SIGNALS:
    void closed();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void addView(QScreen *screen);

    Settings m_settings;
    QList<QPointer<QQuickView>> m_views;
    QElapsedTimer m_shown;
    bool m_haveMouse = false;
    QPoint m_mouse;
};

// Values every saver's QML can read: the photo folder (as a URL) and whether it runs as a small preview
void setSaverContext(class QQmlContext *context, const Settings &settings, bool preview);
