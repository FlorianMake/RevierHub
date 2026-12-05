#ifndef WEATHER_MANAGER_HPP
#define WEATHER_MANAGER_HPP

#include <QObject>
#include <QGeoCoordinate>
#include <QString>

class QNetworkAccessManager;
class QTimer;

class WeatherManager : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool available READ available NOTIFY weatherChanged)
    Q_PROPERTY(double windSpeed READ windSpeed NOTIFY weatherChanged)
    Q_PROPERTY(double windDirection READ windDirection NOTIFY weatherChanged)
    Q_PROPERTY(int precipitationProbability READ precipitationProbability NOTIFY weatherChanged)
    Q_PROPERTY(double precipitation READ precipitation NOTIFY weatherChanged)
    Q_PROPERTY(QString sunrise READ sunrise NOTIFY weatherChanged)
    Q_PROPERTY(QString sunset READ sunset NOTIFY weatherChanged)
    Q_PROPERTY(QString dawn READ dawn NOTIFY weatherChanged)
    Q_PROPERTY(QString dusk READ dusk NOTIFY weatherChanged)

public:
    explicit WeatherManager(QObject *parent = nullptr);

    bool available() const;
    double windSpeed() const;
    double windDirection() const;
    int precipitationProbability() const;
    double precipitation() const;
    QString sunrise() const;
    QString sunset() const;
    QString dawn() const;
    QString dusk() const;

public slots:
    void updateLocation(const QGeoCoordinate &coordinate);

signals:
    void weatherChanged();

private:
    void fetchWeather();

    QNetworkAccessManager *m_networkManager;
    QTimer *m_refreshTimer;
    QGeoCoordinate m_coordinate;
    bool m_available = false;
    double m_windSpeed = 0.0;
    double m_windDirection = 0.0;
    int m_precipitationProbability = 0;
    double m_precipitation = 0.0;
    QString m_sunrise;
    QString m_sunset;
    QString m_dawn;
    QString m_dusk;
};

#endif // WEATHER_MANAGER_HPP
