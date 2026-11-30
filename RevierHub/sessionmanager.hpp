#ifndef SESSIONMANAGER_HPP
#define SESSIONMANAGER_HPP

#include <QObject>

class QTimer;

class SessionManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int sessionId READ sessionId NOTIFY sessionIdChanged)
    Q_PROPERTY(bool pendingDecision READ pendingDecision NOTIFY pendingDecisionChanged)
    Q_PROPERTY(qint64 pendingAgeSeconds READ pendingAgeSeconds
                   NOTIFY pendingDecisionChanged)
    Q_PROPERTY(double pendingDistanceMeters READ pendingDistanceMeters
                   NOTIFY pendingDecisionChanged)

public:
    explicit SessionManager(QObject *parent = nullptr);

    int sessionId() const;
    bool pendingDecision() const;
    qint64 pendingAgeSeconds() const;
    double pendingDistanceMeters() const;

    Q_INVOKABLE void resumePendingSession();
    Q_INVOKABLE void startNewSession();

signals:
    void sessionIdChanged(int sessionId);
    void pendingDecisionChanged();

private slots:
    void pollServiceState();

private:
    void updateState(int sessionId,
                     bool pendingDecision,
                     qint64 pendingAgeSeconds,
                     double pendingDistanceMeters);

    QTimer *m_pollTimer = nullptr;
    int m_sessionId = -1;
    bool m_pendingDecision = false;
    qint64 m_pendingAgeSeconds = -1;
    double m_pendingDistanceMeters = 0;
};

#endif // SESSIONMANAGER_HPP
