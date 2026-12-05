#ifndef SESSIONMANAGER_HPP
#define SESSIONMANAGER_HPP

#include <QObject>

class QTimer;

class SessionManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int sessionId READ sessionId NOTIFY sessionIdChanged)

public:
    explicit SessionManager(QObject *parent = nullptr);

    int sessionId() const;

signals:
    void sessionIdChanged(int sessionId);

private slots:
    void pollServiceState();

private:
    void updateState(int sessionId);

    QTimer *m_pollTimer = nullptr;
    int m_sessionId = -1;
};

#endif // SESSIONMANAGER_HPP
