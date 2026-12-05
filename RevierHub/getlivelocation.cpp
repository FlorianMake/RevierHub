#include "getlivelocation.hpp"

#include <cmath>

#ifdef Q_OS_ANDROID
#include <QtCore/qcoreapplication_platform.h>
#include <QtCore/qnativeinterface.h>
#include <QJniObject>
#include <QTimer>
#endif

namespace {
constexpr double maximumTrailPointAccuracyMeters = 25.0;
constexpr double maximumStoredPointAccuracyMeters = 15.0;
constexpr int requiredInitialAccurateFixes = 3;

}

GetLiveLocation::GetLiveLocation(QObject *parent)
    : QObject(parent)
{
#ifdef Q_OS_ANDROID
    m_backgroundLocationTimer = new QTimer(this);
    m_backgroundLocationTimer->setInterval(1000);
    connect(
        m_backgroundLocationTimer,
        &QTimer::timeout,
        this,
        &GetLiveLocation::pollBackgroundLocation);
    m_backgroundLocationTimer->start();
#else
    m_source = QGeoPositionInfoSource::createDefaultSource(this);

    if (m_source)
    {
        connect(
            m_source,
            &QGeoPositionInfoSource::positionUpdated,
            this,
            &GetLiveLocation::onPositionUpdated);

        m_source->setUpdateInterval(1000);
        m_source->startUpdates();
    }
#endif
}

void GetLiveLocation::onPositionUpdated(
    const QGeoPositionInfo &info)
{
    if (!info.isValid())
        return;

    applyPosition(
        info.coordinate(),
        info.hasAttribute(QGeoPositionInfo::HorizontalAccuracy)
            ? info.attribute(QGeoPositionInfo::HorizontalAccuracy)
            : std::numeric_limits<double>::infinity());

#ifndef Q_OS_ANDROID
    if (info.hasAttribute(QGeoPositionInfo::Direction)
        && std::isfinite(info.attribute(QGeoPositionInfo::Direction))) {
        m_heading = info.attribute(QGeoPositionInfo::Direction);
    } else {
        m_heading = std::numeric_limits<double>::quiet_NaN();
    }
#endif

}

void GetLiveLocation::applyPosition(
    const QGeoCoordinate &coordinate,
    double horizontalAccuracy)
{
    if (!coordinate.isValid())
        return;

    m_currentCoordinate = coordinate;

    if (horizontalAccuracy > maximumTrailPointAccuracyMeters) {
        m_accurateFixes = 0;
    } else {
        if (m_accurateFixes < requiredInitialAccurateFixes)
            ++m_accurateFixes;

        if (m_accurateFixes == requiredInitialAccurateFixes)
            m_hasGpsLock = true;

        if (m_hasGpsLock
            && horizontalAccuracy <= maximumStoredPointAccuracyMeters)
            emit acceptedPositionChanged(m_currentCoordinate, horizontalAccuracy);
    }

    emit locationChanged(m_currentCoordinate);

    if (shallRecenter()) {
        m_currentCenter = m_currentCoordinate;
        emit centerChanged(m_currentCenter);
    }
}

#ifdef Q_OS_ANDROID
void GetLiveLocation::pollBackgroundLocation()
{
    const QJniObject context =
        QNativeInterface::QAndroidApplication::context();
    const jboolean hasFix = QJniObject::callStaticMethod<jboolean>(
        "com/revierhub/app/LocationTrackingService",
        "hasFix",
        "(Landroid/content/Context;)Z",
        context.object());
    if (!hasFix)
        return;

    const double latitude = QJniObject::callStaticMethod<jdouble>(
        "com/revierhub/app/LocationTrackingService",
        "latitude",
        "(Landroid/content/Context;)D",
        context.object());
    const double longitude = QJniObject::callStaticMethod<jdouble>(
        "com/revierhub/app/LocationTrackingService",
        "longitude",
        "(Landroid/content/Context;)D",
        context.object());
    const double altitude = QJniObject::callStaticMethod<jdouble>(
        "com/revierhub/app/LocationTrackingService",
        "altitude",
        "(Landroid/content/Context;)D",
        context.object());
    const double accuracy = QJniObject::callStaticMethod<jdouble>(
        "com/revierhub/app/LocationTrackingService",
        "accuracy",
        "(Landroid/content/Context;)D",
        context.object());
    m_hasGpsLock = QJniObject::callStaticMethod<jboolean>(
        "com/revierhub/app/LocationTrackingService",
        "hasGpsLock",
        "(Landroid/content/Context;)Z",
        context.object());
    m_heading = QJniObject::callStaticMethod<jdouble>(
        "com/revierhub/app/OrientationProvider",
        "heading",
        "(Landroid/content/Context;)D",
        context.object());

    applyPosition(QGeoCoordinate(latitude, longitude, altitude), accuracy);
}
#endif

void GetLiveLocation::updateHeading(double heading)
{
    m_heading = heading;
    emit locationChanged(m_currentCoordinate);
}

QGeoCoordinate GetLiveLocation::currentCoordinate() const
{
    return m_currentCoordinate;
}

QGeoCoordinate GetLiveLocation::currentCenter() const
{
    return m_currentCenter;
}

bool GetLiveLocation::shallRecenter()
{
    double value = m_currentCenter.distanceTo(m_currentCoordinate);

    if(value > 10.00 || !m_currentCenter.isValid()) {
        return true;
    }

    return false;
}
