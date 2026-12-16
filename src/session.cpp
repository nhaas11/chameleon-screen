// SPDX-License-Identifier: MIT
#include "session.h"

#include <QGuiApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QQmlContext>
#include <QQmlError>
#include <QQuickView>
#include <QScreen>
#include <QUrl>

void setSaverContext(QQmlContext *context, const Settings &settings, bool preview)
{
    context->setContextProperty(QStringLiteral("photoFolder"),
                                QUrl::fromLocalFile(settings.photoFolderOrDefault()));
    context->setContextProperty(QStringLiteral("isPreview"), preview);
    context->setContextProperty(QStringLiteral("messageText"),
                                settings.message.isEmpty() ? QStringLiteral("Chameleon") : settings.message);
    context->setContextProperty(QStringLiteral("backgroundColor"), settings.backgroundColor);
    context->setContextProperty(QStringLiteral("textColor"), settings.textColor);
    context->setContextProperty(QStringLiteral("geckoScale"), settings.geckoSize / 100.0);
}

SaverSession::SaverSession(const Settings &settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
{
}

SaverSession::~SaverSession()
{
    close();
}

void SaverSession::show()
{
    if (isShowing()) {
        return;
    }
    m_haveMouse = false;
    m_shown.start();
    const auto screens = QGuiApplication::screens();
    for (QScreen *screen : screens) {
        addView(screen);
    }
}

void SaverSession::addView(QScreen *screen)
{
    const Saver *saver = saverById(m_settings.saver);
    if (!saver) {
        saver = &savers().first();
    }
    auto *view = new QQuickView();
    view->setTitle(QStringLiteral("Chameleon Screen"));
    view->setColor(Qt::black);
    view->setResizeMode(QQuickView::SizeRootObjectToView);
    view->setCursor(Qt::BlankCursor);
    setSaverContext(view->rootContext(), m_settings, false);
    view->setSource(QUrl(saver->qml));
    if (view->status() == QQuickView::Error) {
        for (const QQmlError &error : view->errors()) {
            qWarning("%s", qPrintable(error.toString()));
        }
    }
    view->setScreen(screen);
    view->setGeometry(screen->geometry());
    view->installEventFilter(this);
    view->showFullScreen();
    m_views << view;
}

void SaverSession::close()
{
    if (m_views.isEmpty()) {
        return;
    }
    const auto views = m_views;
    m_views.clear();
    for (const QPointer<QQuickView> &view : views) {
        if (view) {
            view->removeEventFilter(this);
            view->deleteLater();
        }
    }
    Q_EMIT closed();
}

bool SaverSession::eventFilter(QObject *watched, QEvent *event)
{
    switch (event->type()) {
    case QEvent::KeyPress:
    case QEvent::MouseButtonPress:
    case QEvent::Wheel:
    case QEvent::TouchBegin:
        // A moment's grace: the windows appearing must not close them
        if (m_shown.elapsed() > 500) {
            close();
            return true;
        }
        break;
    case QEvent::MouseMove: {
        // The pointer "arrives" in a new window without being touched: only real movement counts
        const QPoint position = static_cast<QMouseEvent *>(event)->globalPosition().toPoint();
        if (!m_haveMouse) {
            m_haveMouse = true;
            m_mouse = position;
        } else if ((position - m_mouse).manhattanLength() > 24 && m_shown.elapsed() > 500) {
            close();
            return true;
        }
        break;
    }
    case QEvent::Close:
        close();
        break;
    default:
        break;
    }
    return QObject::eventFilter(watched, event);
}
