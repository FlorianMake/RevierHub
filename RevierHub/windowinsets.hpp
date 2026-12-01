#ifndef WINDOWINSETS_HPP
#define WINDOWINSETS_HPP

#include <QObject>

class QTimer;

class WindowInsets : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int left READ left NOTIFY insetsChanged)
    Q_PROPERTY(int top READ top NOTIFY insetsChanged)
    Q_PROPERTY(int right READ right NOTIFY insetsChanged)
    Q_PROPERTY(int bottom READ bottom NOTIFY insetsChanged)
    Q_PROPERTY(bool ready READ ready NOTIFY insetsChanged)

public:
    explicit WindowInsets(QObject *parent = nullptr);

    int left() const { return m_left; }
    int top() const { return m_top; }
    int right() const { return m_right; }
    int bottom() const { return m_bottom; }
    bool ready() const { return m_ready; }

signals:
    void insetsChanged();

private:
    void refresh();

    QTimer *m_timer = nullptr;
    int m_left = 0;
    int m_top = 0;
    int m_right = 0;
    int m_bottom = 0;
    int m_pendingLeft = 0;
    int m_pendingTop = 0;
    int m_pendingRight = 0;
    int m_pendingBottom = 0;
    int m_pendingSamples = 0;
    bool m_ready = false;
};

#endif
