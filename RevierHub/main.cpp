#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QCoreApplication>
#include <QDebug>
#include <QGeoServiceProvider>
#include <QString>
#include <QSslSocket>
#include <QPermission>
#include <QLocationPermission>
#include <QGeoPositionInfo>
#include <QQmlContext>
#include <QDirIterator>
#include <QDateTime>
#include <QStandardPaths>
#include <QFile>
#include <QSaveFile>
#include <QUrl>
#include <QStringList>

#ifdef Q_OS_ANDROID
#include <QJniObject>
#endif

#include "getlivelocation.hpp"
#include "sessionmanager.hpp"
#include "trailmanager.hpp"
#include "weathermanager.hpp"
#include "windowinsets.hpp"

#include "Database/databasemanager.hpp"

namespace {
constexpr char mapTilerApiKey[] = "BCUiLcvKmomeRGpKOIea";

#ifdef Q_OS_ANDROID
void startLocationTrackingService()
{
    QJniObject::callStaticMethod<void>(
        "com/revierhub/app/LocationTrackingService",
        "start",
        "(Landroid/content/Context;)V",
        QNativeInterface::QAndroidApplication::context());
}

void stopLocationTrackingService()
{
    QJniObject::callStaticMethod<void>(
        "com/revierhub/app/LocationTrackingService",
        "stop",
        "(Landroid/content/Context;)V",
        QNativeInterface::QAndroidApplication::context());
}
#endif

QStringList installHuntingStyles()
{
    QFile source("assets:/styles/hunting.json");
    if (!source.open(QIODevice::ReadOnly)) {
        source.setFileName(":/qt/qml/RevierHub/android/assets/styles/hunting.json");
        if (!source.open(QIODevice::ReadOnly)) {
            qWarning() << "Failed to read bundled Hunting style:" << source.errorString();
            return {};
        }
    }

    const QString dataPath = QStandardPaths::writableLocation(
        QStandardPaths::AppDataLocation);
    if (!QDir().mkpath(dataPath)) {
        qWarning() << "Failed to create Hunting style directory:" << dataPath;
        return {};
    }

    const QByteArray styleTemplate = source.readAll();
    const struct {
        QString fileName;
        bool showContours;
        bool showStreetNames;
    } variants[] = {
        { "hunting.json", false, true },
        { "hunting-contours.json", true, true },
        { "hunting-minimal.json", false, false },
        { "hunting-contours-minimal.json", true, false }
    };

    QStringList styleUrls;
    for (const auto &variant : variants) {
        QByteArray style = styleTemplate;
        style.replace("__MAPTILER_API_KEY__", mapTilerApiKey);
        style.replace("__CONTOUR_VISIBILITY__",
                      variant.showContours ? "visible" : "none");
        style.replace("__STREET_NAMES_VISIBILITY__",
                      variant.showStreetNames ? "visible" : "none");

        const QString stylePath = dataPath + "/" + variant.fileName;
        QSaveFile destination(stylePath);
        if (!destination.open(QIODevice::WriteOnly)) {
            qWarning() << "Failed to write Hunting style:" << destination.errorString();
            return {};
        }

        if (destination.write(style) != style.size() || !destination.commit()) {
            qWarning() << "Failed to install Hunting style:" << destination.errorString();
            return {};
        }

        styleUrls.append(QUrl::fromLocalFile(stylePath).toString());
    }

    return styleUrls;
}
}

int main(int argc, char *argv[])
{
    qputenv("QSG_RENDER_LOOP", "basic");
    QGuiApplication app(argc, argv);
    app.setOrganizationName("RevierHub");
    app.setApplicationName("RevierHub");

    QLocationPermission permission;

    permission.setAccuracy(QLocationPermission::Precise);
    permission.setAvailability(QLocationPermission::Always);

    /*
    // use this to create a output for each single file in the application... helpful for finding new icons!!!!11
    QDirIterator it(":", QDirIterator::Subdirectories);
    while (it.hasNext()) {
        qDebug() << it.next();
    }
    */

    qApp->requestPermission(
        permission,
        [](const QPermission &permission)
        {
            if (permission.status() == Qt::PermissionStatus::Granted)
            {
                qDebug() << "Location permission granted";
#ifdef Q_OS_ANDROID
                startLocationTrackingService();
#endif
            }
            else
            {
                qDebug() << "Location permission denied";
            }
        });

#ifdef Q_OS_ANDROID
    QObject::connect(
        &app,
        &QCoreApplication::aboutToQuit,
        []() {
            stopLocationTrackingService();
        });
#endif

    DatabaseManager* db = new DatabaseManager(&app);
    if (!db->init()) {
        qWarning() << "Database failed to initialize!";
        return -1;
    }

    const QStringList huntingStyleUrls = installHuntingStyles();
    if (huntingStyleUrls.size() != 4)
        return -1;

    int sessionId = -1;
#ifndef Q_OS_ANDROID
    constexpr int sessionResumeWindowMinutes = 150;
    switch (db->resumeSessionWithRecentPoint(
                sessionResumeWindowMinutes, sessionId)) {
    case DatabaseManager::SessionResumeResult::Resumed:
        qDebug() << "Resuming trail session" << sessionId;
        break;
    case DatabaseManager::SessionResumeResult::NoResumableSession:
        sessionId = db->startSession();
        break;
    case DatabaseManager::SessionResumeResult::Error:
        qWarning() << "Failed to check for a resumable trail session";
        return -1;
    }
    if (sessionId < 0) {
        qWarning() << "Failed to start trail session";
        return -1;
    }
#endif

    TrailManager trails(db, sessionId);
    SessionManager sessionManager(&app);
#ifdef Q_OS_ANDROID
    QObject::connect(
        &sessionManager,
        &SessionManager::sessionIdChanged,
        &trails,
        &TrailManager::setSessionId);
#endif

    // Force Qt to scan lib/arm64 for all plugin types
    QString libPath = "/data/app/~~.../lib/arm64"; // we need the dynamic path
    QString libDir = QCoreApplication::applicationDirPath();
    app.addLibraryPath(libDir);

    GetLiveLocation liveLocation;
    WeatherManager weather;
    WindowInsets windowInsets;

    // Also try setting QT_PLUGIN_PATH env var
    qputenv("QT_PLUGIN_PATH", libDir.toUtf8());
    qputenv("QT_GEOSERVICES_PLUGIN_PATH", libDir.toUtf8());

    // On Android, plugins are in lib/arm64 — add it explicitly
    QString pluginPath = QCoreApplication::applicationDirPath() + "/../lib/arm64";
    app.addLibraryPath(pluginPath);

#ifndef Q_OS_ANDROID
    QGeoCoordinate lastRecordedTrailCoordinate;
    QDateTime lastRecordedTrailTime;
    QObject::connect(
        &liveLocation,
        &GetLiveLocation::acceptedPositionChanged,
        db,
        [db, sessionId, &lastRecordedTrailCoordinate, &lastRecordedTrailTime](
            const QGeoCoordinate &coordinate,
            double horizontalAccuracy) {
            const QDateTime now = QDateTime::currentDateTimeUtc();
            const bool hasLastPoint = lastRecordedTrailCoordinate.isValid()
                                      && lastRecordedTrailTime.isValid();
            if (hasLastPoint
                && lastRecordedTrailCoordinate.distanceTo(coordinate) < 10.0
                && lastRecordedTrailTime.secsTo(now) < 120) {
                return;
            }

            db->addTrailPoint(sessionId, coordinate, horizontalAccuracy);
            lastRecordedTrailCoordinate = coordinate;
            lastRecordedTrailTime = now;
        });
#endif
    QObject::connect(
        &liveLocation,
        &GetLiveLocation::acceptedPositionChanged,
        &weather,
        [&weather](const QGeoCoordinate &coordinate, double) {
            weather.updateLocation(coordinate);
        });
#ifndef Q_OS_ANDROID
    QObject::connect(
        &app,
        &QCoreApplication::aboutToQuit,
        db,
        [db, sessionId]() {
            db->endSession(sessionId);
        });
#endif

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

    engine.rootContext()->setContextProperty(
        "liveLocation",
        &liveLocation);

    engine.rootContext()->setContextProperty(
        "trails",
        &trails);
    engine.rootContext()->setContextProperty(
        "sessionManager",
        &sessionManager);
    engine.rootContext()->setContextProperty(
        "weather",
        &weather);
    engine.rootContext()->setContextProperty(
        "windowInsets",
        &windowInsets);
    engine.rootContext()->setContextProperty(
        "database",
        db);
    engine.rootContext()->setContextProperty(
        "huntingStyleUrls",
        huntingStyleUrls);
    engine.rootContext()->setContextProperty(
        "mapTilerApiKey",
        mapTilerApiKey);

    engine.loadFromModule("RevierHub", "Main");

    return QGuiApplication::exec();
}
