#include "windowinsets.hpp"

#include <QTimer>
#include <QDebug>

#ifdef Q_OS_ANDROID
#include <QtCore/qcoreapplication_platform.h>
#include <QtCore/qnativeinterface.h>
#include <QJniObject>
#endif

WindowInsets::WindowInsets(QObject *parent)
    : QObject(parent)
{
    m_timer = new QTimer(this);
    m_timer->setInterval(250);
    connect(m_timer, &QTimer::timeout, this, &WindowInsets::refresh);
    refresh();
    m_timer->start();
}

void WindowInsets::refresh()
{
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;

#ifdef Q_OS_ANDROID
    left = QJniObject::callStaticMethod<jint>(
        "com/revierhub/app/WindowInsetsProvider",
        "left",
        "()I");
    top = QJniObject::callStaticMethod<jint>(
        "com/revierhub/app/WindowInsetsProvider",
        "top",
        "()I");
    right = QJniObject::callStaticMethod<jint>(
        "com/revierhub/app/WindowInsetsProvider",
        "right",
        "()I");
    bottom = QJniObject::callStaticMethod<jint>(
        "com/revierhub/app/WindowInsetsProvider",
        "bottom",
        "()I");
#endif

    if (left == 0 && top == 0 && right == 0 && bottom == 0
        && (m_left != 0 || m_top != 0 || m_right != 0 || m_bottom != 0)) {
        return;
    }

    if (left != m_pendingLeft || top != m_pendingTop
        || right != m_pendingRight || bottom != m_pendingBottom) {
        m_pendingLeft = left;
        m_pendingTop = top;
        m_pendingRight = right;
        m_pendingBottom = bottom;
        m_pendingSamples = 1;
        return;
    }

    if (m_pendingSamples < 2) {
        ++m_pendingSamples;
        return;
    }

    if (left == m_left && top == m_top
        && right == m_right && bottom == m_bottom) {
        if (!m_ready) {
            m_ready = true;
            emit insetsChanged();
        }
        return;
    }

    m_left = left;
    m_top = top;
    m_right = right;
    m_bottom = bottom;
    m_ready = true;
    qDebug() << "Window insets changed:"
             << m_left << m_top << m_right << m_bottom;
    emit insetsChanged();
}
