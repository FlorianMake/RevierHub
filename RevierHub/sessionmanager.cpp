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

bool SessionManager::pendingDecision() const
{
    return m_pendingDecision;
}

qint64 SessionManager::pendingAgeSeconds() const
{
    return m_pendingAgeSeconds;
}

double SessionManager::pendingDistanceMeters() const
{
    return m_pendingDistanceMeters;
}

void SessionManager::resumePendingSession()
{
#ifdef Q_OS_ANDROID
    const QJniObject context =
        QNativeInterface::QAndroidApplication::context();
    QJniObject::callStaticMethod<void>(
        "com/revierhub/app/LocationTrackingService",
        "resumePendingSession",
        "(Landroid/content/Context;)V",
        context.object());
#endif
}

void SessionManager::startNewSession()
{
#ifdef Q_OS_ANDROID
    const QJniObject context =
        QNativeInterface::QAndroidApplication::context();
    QJniObject::callStaticMethod<void>(
        "com/revierhub/app/LocationTrackingService",
        "startNewSession",
        "(Landroid/content/Context;)V",
        context.object());
#endif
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
    const bool pendingDecision = QJniObject::callStaticMethod<jboolean>(
        "com/revierhub/app/LocationTrackingService",
        "hasPendingSession",
        "(Landroid/content/Context;)Z",
        context.object());
    const qint64 pendingAgeSeconds = QJniObject::callStaticMethod<jlong>(
        "com/revierhub/app/LocationTrackingService",
        "pendingSessionAgeSeconds",
        "(Landroid/content/Context;)J",
        context.object());
    const double pendingDistanceMeters = QJniObject::callStaticMethod<jdouble>(
        "com/revierhub/app/LocationTrackingService",
        "pendingSessionDistanceMeters",
        "(Landroid/content/Context;)D",
        context.object());

    updateState(
        sessionId,
        pendingDecision,
        pendingAgeSeconds,
        pendingDistanceMeters);
#endif
}

void SessionManager::updateState(
    int sessionId,
    bool pendingDecision,
    qint64 pendingAgeSeconds,
    double pendingDistanceMeters)
{
    if (m_sessionId != sessionId) {
        m_sessionId = sessionId;
        emit sessionIdChanged(m_sessionId);
    }

    if (m_pendingDecision != pendingDecision
        || m_pendingAgeSeconds != pendingAgeSeconds
        || m_pendingDistanceMeters != pendingDistanceMeters) {
        m_pendingDecision = pendingDecision;
        m_pendingAgeSeconds = pendingAgeSeconds;
        m_pendingDistanceMeters = pendingDistanceMeters;
        emit pendingDecisionChanged();
    }
}
