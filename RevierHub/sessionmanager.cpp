#include "sessionmanager.hpp"

#include <QTimer>

#ifdef Q_OS_ANDROID
#include <QtCore/qcoreapplication_platform.h>
#include <QtCore/qnativeinterface.h>
#include <QJniObject>
#endif

SessionManager::SessionManager(QObject *parent)
    : QObject(parent)
{
#ifdef Q_OS_ANDROID
    m_pollTimer = new QTimer(this);
    m_pollTimer->setInterval(1000);
    connect(m_pollTimer, &QTimer::timeout,
            this, &SessionManager::pollServiceState);
    m_pollTimer->start();
    pollServiceState();
#endif
}

int SessionManager::sessionId() const
{
    return m_sessionId;
}

void SessionManager::pollServiceState()
{
#ifdef Q_OS_ANDROID
    const QJniObject context =
        QNativeInterface::QAndroidApplication::context();
    const int sessionId = QJniObject::callStaticMethod<jint>(
        "com/revierhub/app/LocationTrackingService",
        "sessionId",
        "(Landroid/content/Context;)I",
        context.object());
    updateState(sessionId);
#endif
}

void SessionManager::updateState(int sessionId)
{
    if (m_sessionId != sessionId) {
        m_sessionId = sessionId;
        emit sessionIdChanged(m_sessionId);
    }
}
