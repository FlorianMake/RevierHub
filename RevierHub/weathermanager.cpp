#include "weathermanager.hpp"

#include <cmath>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDate>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QScopeGuard>
#include <QTimer>
#include <QUrlQuery>
#include <QtMath>

namespace {
constexpr int weatherRefreshIntervalMs = 10 * 60 * 1000;

QString civilTwilightTime(
    const QDate &date,
    double latitude,
    double longitude,
    int utcOffsetSeconds,
    bool morning)
{
    constexpr double civilTwilightZenith = 96.0;
    const double dayOfYear = date.dayOfYear();
    const double longitudeHour = longitude / 15.0;
    const double hour = morning ? 6.0 : 18.0;
    const double approximateTime =
        dayOfYear + (hour - longitudeHour) / 24.0;
    const double meanAnomaly = 0.9856 * approximateTime - 3.289;
    double sunLongitude = meanAnomaly
                          + 1.916 * qSin(qDegreesToRadians(meanAnomaly))
                          + 0.020 * qSin(qDegreesToRadians(2.0 * meanAnomaly))
                          + 282.634;
    sunLongitude = std::fmod(sunLongitude, 360.0);
    if (sunLongitude < 0.0)
        sunLongitude += 360.0;

    double rightAscension = qRadiansToDegrees(
        qAtan(0.91764 * qTan(qDegreesToRadians(sunLongitude))));
    rightAscension = std::fmod(rightAscension, 360.0);
    if (rightAscension < 0.0)
        rightAscension += 360.0;

    const int longitudeQuadrant =
        static_cast<int>(qFloor(sunLongitude / 90.0)) * 90;
    const int rightAscensionQuadrant =
        static_cast<int>(qFloor(rightAscension / 90.0)) * 90;
    rightAscension += longitudeQuadrant - rightAscensionQuadrant;
    rightAscension /= 15.0;

    const double sinDeclination =
        0.39782 * qSin(qDegreesToRadians(sunLongitude));
    const double cosDeclination = qCos(qAsin(sinDeclination));
    const double latitudeRadians = qDegreesToRadians(latitude);
    const double cosineHourAngle =
        (qCos(qDegreesToRadians(civilTwilightZenith))
         - sinDeclination * qSin(latitudeRadians))
        / (cosDeclination * qCos(latitudeRadians));

    if (cosineHourAngle > 1.0 || cosineHourAngle < -1.0)
        return "--:--";

    double hourAngle = qRadiansToDegrees(qAcos(cosineHourAngle));
    if (morning)
        hourAngle = 360.0 - hourAngle;
    hourAngle /= 15.0;

    const double localMeanTime =
        hourAngle + rightAscension - 0.06571 * approximateTime - 6.622;
    double utcTime = localMeanTime - longitudeHour;
    utcTime = std::fmod(utcTime, 24.0);
    if (utcTime < 0.0)
        utcTime += 24.0;

    int localMinutes = qRound(utcTime * 60.0)
                       + qRound(utcOffsetSeconds / 60.0);
    localMinutes %= 24 * 60;
    if (localMinutes < 0)
        localMinutes += 24 * 60;

    return QString("%1:%2")
        .arg(localMinutes / 60, 2, 10, QChar('0'))
        .arg(localMinutes % 60, 2, 10, QChar('0'));
}
}

WeatherManager::WeatherManager(QObject *parent)
    : QObject(parent),
      m_networkManager(new QNetworkAccessManager(this)),
      m_refreshTimer(new QTimer(this))
{
    m_refreshTimer->setInterval(weatherRefreshIntervalMs);
    connect(m_refreshTimer, &QTimer::timeout, this, &WeatherManager::fetchWeather);
}

bool WeatherManager::available() const
{
    return m_available;
}

double WeatherManager::windSpeed() const
{
    return m_windSpeed;
}

double WeatherManager::windDirection() const
{
    return m_windDirection;
}

int WeatherManager::precipitationProbability() const
{
    return m_precipitationProbability;
}

double WeatherManager::precipitation() const
{
    return m_precipitation;
}

QString WeatherManager::dawn() const
{
    return m_dawn;
}

QString WeatherManager::dusk() const
{
    return m_dusk;
}

QString WeatherManager::sunrise() const
{
    return m_sunrise;
}

QString WeatherManager::sunset() const
{
    return m_sunset;
}

void WeatherManager::updateLocation(const QGeoCoordinate &coordinate)
{
    if (!coordinate.isValid())
        return;

    m_coordinate = coordinate;
    if (!m_refreshTimer->isActive()) {
        fetchWeather();
        m_refreshTimer->start();
    }
}

void WeatherManager::fetchWeather()
{
    if (!m_coordinate.isValid())
        return;

    QUrl url("https://api.open-meteo.com/v1/forecast");
    QUrlQuery query;
    query.addQueryItem("latitude", QString::number(m_coordinate.latitude(), 'f', 6));
    query.addQueryItem("longitude", QString::number(m_coordinate.longitude(), 'f', 6));
    query.addQueryItem("current",
                       "wind_speed_10m,wind_direction_10m,precipitation");
    query.addQueryItem("hourly", "precipitation_probability");
    query.addQueryItem("daily", "sunrise,sunset");
    query.addQueryItem("forecast_days", "1");
    query.addQueryItem("timezone", "auto");
    url.setQuery(query);

    QNetworkReply *reply = m_networkManager->get(QNetworkRequest(url));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        const auto cleanupReply = qScopeGuard([reply]() { reply->deleteLater(); });
        if (reply->error() != QNetworkReply::NoError) {
            qWarning() << "Weather request failed:" << reply->errorString();
            return;
        }

        const QJsonDocument document = QJsonDocument::fromJson(reply->readAll());
        const QJsonObject root = document.object();
        const QJsonObject current = root.value("current").toObject();
        const QJsonObject hourly = root.value("hourly").toObject();
        const QJsonObject daily = root.value("daily").toObject();
        const QJsonArray hourlyTimes = hourly.value("time").toArray();
        const QJsonArray hourlyProbabilities =
            hourly.value("precipitation_probability").toArray();
        const QJsonArray dailySunrises = daily.value("sunrise").toArray();
        const QJsonArray dailySunsets = daily.value("sunset").toArray();

        if (current.isEmpty()
            || hourlyTimes.size() != hourlyProbabilities.size()) {
            qWarning() << "Weather response did not contain the expected data";
            return;
        }

        const QString currentTime = current.value("time").toString();
        int timeIndex = -1;
        for (int index = 0; index < hourlyTimes.size(); ++index) {
            if (hourlyTimes.at(index).toString() <= currentTime) {
                timeIndex = index;
            }
        }
        if (timeIndex < 0) {
            qWarning() << "Weather response did not contain a matching hourly forecast";
            return;
        }

        m_windSpeed = current.value("wind_speed_10m").toDouble();
        m_windDirection = current.value("wind_direction_10m").toDouble();
        m_precipitation = current.value("precipitation").toDouble();
        m_precipitationProbability = hourlyProbabilities.at(timeIndex).toInt();
        m_sunrise = dailySunrises.isEmpty()
                         ? QString("--:--")
                         : dailySunrises.first().toString().section('T', 1);
        m_sunset = dailySunsets.isEmpty()
                        ? QString("--:--")
                        : dailySunsets.first().toString().section('T', 1);
        const QDate localDate = QDate::fromString(
            currentTime.left(10), Qt::ISODate);
        const int utcOffsetSeconds = root.value("utc_offset_seconds").toInt();
        m_dawn = civilTwilightTime(
            localDate,
            m_coordinate.latitude(),
            m_coordinate.longitude(),
            utcOffsetSeconds,
            true);
        m_dusk = civilTwilightTime(
            localDate,
            m_coordinate.latitude(),
            m_coordinate.longitude(),
            utcOffsetSeconds,
            false);
        m_available = true;
        emit weatherChanged();
    });
}
