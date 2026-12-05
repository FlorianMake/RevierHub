#include "databasemanager.hpp"
#include <QSqlQuery>
#include <QSqlError>
#include <QStandardPaths>
#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QStringList>
#include <QVariantMap>
#include <QDir>
#include <QDateTime>
#include <QUrl>
#include <QDesktopServices>

#include <QDebug>

#ifdef Q_OS_ANDROID
#include <QtCore/qcoreapplication_platform.h>
#include <QtCore/qnativeinterface.h>
#include <QJniObject>
#endif

DatabaseManager::DatabaseManager(QObject *parent) : QObject(parent) {}

DatabaseManager::~DatabaseManager()
{
    if (m_db.isOpen())
        m_db.close();
}

bool DatabaseManager::init()
{
    QString dbPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
    + "/revierhub.db";

    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(dbPath);

    if (!m_db.open()) {
        qDebug() << "DB open failed:" << m_db.lastError().text();
        return false;
    }

    qDebug() << "DB opened at:" << dbPath;
    return createTables();
}

bool DatabaseManager::createTables()
{
    QSqlQuery q;

    if (!q.exec("PRAGMA foreign_keys = ON")) {
        qWarning() << "Failed to enable foreign keys:" << q.lastError().text();
        return false;
    }

    if (!q.exec("CREATE TABLE IF NOT EXISTS schema_version ("
                "version INTEGER PRIMARY KEY)")) {
        qWarning() << "Failed to create schema version table:"
                   << q.lastError().text();
        return false;
    }

    int currentVersion = 0;
    if (!q.exec("SELECT COALESCE(MAX(version), 0) FROM schema_version")
        || !q.next()) {
        qWarning() << "Failed to read schema version:" << q.lastError().text();
        return false;
    }
    currentVersion = q.value(0).toInt();

    const QStringList migrations = {
        ":/qt/qml/RevierHub/database/migrations/001_initial_schema.sql",
        ":/qt/qml/RevierHub/database/migrations/002_trail_point_accuracy.sql",
        ":/qt/qml/RevierHub/database/migrations/003_hunting_area_drafts.sql"
    };

    for (int index = currentVersion; index < migrations.size(); ++index) {
        QFile migrationFile(migrations.at(index));
        if (!migrationFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            qWarning() << "Failed to open database migration:"
                       << migrationFile.fileName()
                       << migrationFile.errorString();
            return false;
        }

        if (!m_db.transaction()) {
            qWarning() << "Failed to begin database migration transaction:"
                       << m_db.lastError().text();
            return false;
        }

        const QStringList statements =
            QString::fromUtf8(migrationFile.readAll()).split(
                ';', Qt::SkipEmptyParts);
        bool migrationSucceeded = true;
        for (const QString &statement : statements) {
            const QString trimmedStatement = statement.trimmed();
            if (trimmedStatement.isEmpty())
                continue;

            if (q.exec(trimmedStatement))
                continue;

            const QString error = q.lastError().text();
            if (error.contains("duplicate column name"))
                continue;

            qWarning() << "Failed to apply database migration"
                       << index + 1 << ":" << error;
            migrationSucceeded = false;
            break;
        }

        if (!migrationSucceeded
            || !q.exec(QString("INSERT INTO schema_version (version) VALUES (%1)")
                           .arg(index + 1))
            || !m_db.commit()) {
            qWarning() << "Failed to commit database migration" << index + 1;
            m_db.rollback();
            return false;
        }
    }

    return true;
}

int DatabaseManager::startSession()
{
    QSqlQuery q;
    q.prepare("INSERT INTO sessions (started_at) VALUES (?)");
    q.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODate));
    q.exec();
    m_currentSession = q.lastInsertId().toInt();
    return m_currentSession;
}

DatabaseManager::SessionResumeResult
DatabaseManager::resumeSessionWithRecentPoint(int maximumAgeMinutes,
                                              int &sessionId)
{
    if (maximumAgeMinutes <= 0) {
        qWarning() << "Session resume window must be positive";
        return SessionResumeResult::Error;
    }

    QSqlQuery q;
    if (!q.exec(R"(
        SELECT sessions.id,
               MAX(CAST(strftime('%s', trail_points.timestamp) AS INTEGER))
        FROM sessions
        JOIN trail_points ON trail_points.session_id = sessions.id
        WHERE sessions.ended_at IS NULL
        GROUP BY sessions.id
    )")) {
        qWarning() << "Failed to find resumable trail session:" << q.lastError().text();
        return SessionResumeResult::Error;
    }

    int mostRecentSessionId = -1;
    qint64 mostRecentPointSeconds = -1;
    while (q.next()) {
        bool isEpochTimestamp = false;
        const qint64 latestPointSeconds = q.value(1).toLongLong(&isEpochTimestamp);
        if (!isEpochTimestamp) {
            qWarning() << "Ignoring trail session with an invalid latest point timestamp";
            continue;
        }

        if (latestPointSeconds > mostRecentPointSeconds) {
            mostRecentPointSeconds = latestPointSeconds;
            mostRecentSessionId = q.value(0).toInt();
        }
    }

    if (mostRecentSessionId < 0
        || QDateTime::currentSecsSinceEpoch() - mostRecentPointSeconds
            > maximumAgeMinutes * 60) {
        return SessionResumeResult::NoResumableSession;
    }

    m_currentSession = mostRecentSessionId;
    sessionId = m_currentSession;
    return SessionResumeResult::Resumed;
}

void DatabaseManager::endSession(int sessionId)
{
    QSqlQuery q;
    q.prepare("UPDATE sessions SET ended_at = ? WHERE id = ?");
    q.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODate));
    q.addBindValue(sessionId);
    q.exec();
}

void DatabaseManager::addTrailPoint(int sessionId, const QGeoCoordinate &coord,
                                    double horizontalAccuracy, double dwellSeconds)
{
    QSqlQuery q;
    q.prepare("INSERT INTO trail_points "
              "(session_id, lat, lon, timestamp, dwell_seconds, horizontal_accuracy) "
              "VALUES (?, ?, ?, ?, ?, ?)");
    q.addBindValue(sessionId);
    q.addBindValue(coord.latitude());
    q.addBindValue(coord.longitude());
    q.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODate));
    q.addBindValue(dwellSeconds);
    q.addBindValue(horizontalAccuracy);
    if (!q.exec())
        qWarning() << "Failed to add trail point:" << q.lastError().text();
}

void DatabaseManager::deleteOlderThan(int days)
{
    QSqlQuery q;
    q.prepare("DELETE FROM trail_points WHERE timestamp < datetime('now', ? || ' days')");
    q.addBindValue(QString("-%1").arg(days));
    q.exec();

    // Clean up orphaned sessions
    q.exec("DELETE FROM sessions WHERE id NOT IN "
           "(SELECT DISTINCT session_id FROM trail_points)");
}

int DatabaseManager::getTrailPoints() {
    QSqlQuery q;
    q.prepare("SELECT COUNT(*) FROM trail_points");
    if (!q.exec())
        return -1;

    if (q.next())
        return q.value(0).toInt();

    return -1;
}

QString DatabaseManager::lastExportError() const
{
    return m_lastExportError;
}

void DatabaseManager::setLastExportError(const QString &error)
{
    if (m_lastExportError == error)
        return;

    m_lastExportError = error;
    emit lastExportErrorChanged();
}

QString DatabaseManager::exportTracks()
{
    setLastExportError({});

    QJsonArray tracks;
    QSqlQuery tracksQuery(m_db);
    if (!tracksQuery.exec(R"(
            SELECT sessions.id,
                   sessions.started_at,
                   sessions.ended_at,
                   trail_points.lat,
                   trail_points.lon,
                   trail_points.timestamp,
                   trail_points.dwell_seconds,
                   trail_points.horizontal_accuracy
            FROM sessions
            LEFT JOIN trail_points
                ON trail_points.session_id = sessions.id
            ORDER BY sessions.started_at ASC,
                     sessions.id ASC,
                     trail_points.timestamp ASC,
                     trail_points.id ASC
        )")) {
        const QString error =
            "Failed to read trail data: " + tracksQuery.lastError().text();
        qWarning() << error;
        setLastExportError(error);
        return {};
    }

    int currentSessionId = -1;
    QJsonObject currentTrack;
    QJsonArray currentPoints;
    while (tracksQuery.next()) {
        const int sessionId = tracksQuery.value(0).toInt();
        if (sessionId != currentSessionId) {
            if (currentSessionId >= 0) {
                currentTrack.insert("points", currentPoints);
                tracks.append(currentTrack);
            }

            currentSessionId = sessionId;
            currentTrack = QJsonObject{
                { "id", sessionId },
                { "startedAt", tracksQuery.value(1).toString() }
            };
            if (tracksQuery.value(2).isNull())
                currentTrack.insert("endedAt", QJsonValue::Null);
            else
                currentTrack.insert("endedAt", tracksQuery.value(2).toString());
            currentPoints = {};
        }

        if (!tracksQuery.value(3).isNull()) {
            QJsonObject point;
            point.insert("latitude", tracksQuery.value(3).toDouble());
            point.insert("longitude", tracksQuery.value(4).toDouble());
            point.insert("timestamp", tracksQuery.value(5).toString());
            point.insert("dwellSeconds", tracksQuery.value(6).toDouble());
            if (tracksQuery.value(7).isNull())
                point.insert("accuracyMeters", QJsonValue::Null);
            else
                point.insert("accuracyMeters", tracksQuery.value(7).toDouble());
            currentPoints.append(point);
        }
    }
    if (currentSessionId >= 0) {
        currentTrack.insert("points", currentPoints);
        tracks.append(currentTrack);
    }

    const QDateTime exportTime = QDateTime::currentDateTimeUtc();
    const QString timestamp =
        exportTime.toString("yyyy-MM-dd_HHmmss'Z'");
    const QString fileName = "revierhub-tracks-" + timestamp + ".json";
    const QString exportDirectory =
        QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    if (!QDir().mkpath(exportDirectory)) {
        const QString error =
            "Failed to create export directory: " + exportDirectory;
        qWarning() << error;
        setLastExportError(error);
        return {};
    }

    QJsonObject exportObject;
    exportObject.insert("exportedAt", exportTime.toString(Qt::ISODate));
    exportObject.insert("tracks", tracks);

    const QString filePath = exportDirectory + "/" + fileName;
    QFile exportFile(filePath);
    if (!exportFile.open(QIODevice::WriteOnly | QIODevice::Truncate)
        || exportFile.write(QJsonDocument(exportObject).toJson(QJsonDocument::Indented))
            < 0) {
        const QString error =
            "Failed to write export file: " + exportFile.errorString();
        qWarning() << error;
        setLastExportError(error);
        return {};
    }
    exportFile.close();

#ifdef Q_OS_ANDROID
    const QJniObject context =
        QNativeInterface::QAndroidApplication::context();
    const QJniObject javaPath =
        QJniObject::fromString(filePath);
    const QJniObject javaFileName =
        QJniObject::fromString(fileName);
    QJniObject::callStaticMethod<void>(
        "com/revierhub/app/ShareUtils",
        "shareJson",
        "(Landroid/content/Context;Ljava/lang/String;Ljava/lang/String;)V",
        context.object(),
        javaPath.object<jstring>(),
        javaFileName.object<jstring>());
#else
    QDesktopServices::openUrl(QUrl::fromLocalFile(exportDirectory));
#endif

    return filePath;
}


QList<QGeoCoordinate> DatabaseManager::getTrailPoints(int sessionId)
{
    QList<QGeoCoordinate> points;
    QSqlQuery q;

    q.prepare("SELECT lat, lon FROM trail_points WHERE session_id = ? ORDER BY timestamp ASC");
    q.addBindValue(sessionId);

    q.exec();
    while (q.next()) {
        points.append(QGeoCoordinate(q.value(0).toDouble(), q.value(1).toDouble()));
    }
    return points;
}

bool DatabaseManager::verticesFromVariantList(const QVariantList &values,
                                              QList<QGeoCoordinate> *points) const
{
    points->clear();
    for (const QVariant &value : values) {
        if (!value.canConvert<QGeoCoordinate>()) {
            qWarning() << "Invalid hunting area vertex";
            return false;
        }

        const QGeoCoordinate coordinate = value.value<QGeoCoordinate>();
        if (!coordinate.isValid()) {
            qWarning() << "Invalid hunting area coordinate";
            return false;
        }
        points->append(coordinate);
    }

    return true;
}

QVariantList DatabaseManager::huntingAreas() const
{
    QVariantList areas;
    QSqlQuery areasQuery(m_db);
    if (!areasQuery.exec("SELECT id, name, is_draft FROM hunting_areas ORDER BY id")) {
        qWarning() << "Failed to load hunting areas:" << areasQuery.lastError().text();
        return areas;
    }

    QSqlQuery verticesQuery(m_db);
    verticesQuery.prepare("SELECT lat, lon FROM hunting_area_vertices "
                          "WHERE area_id = ? ORDER BY vertex_index");
    while (areasQuery.next()) {
        QVariantList points;
        verticesQuery.bindValue(0, areasQuery.value(0));
        if (!verticesQuery.exec()) {
            qWarning() << "Failed to load hunting area vertices:"
                       << verticesQuery.lastError().text();
            continue;
        }
        while (verticesQuery.next())
            points.append(QVariant::fromValue(QGeoCoordinate(
                verticesQuery.value(0).toDouble(), verticesQuery.value(1).toDouble())));

        QVariantMap area;
        area.insert("id", areasQuery.value(0).toInt());
        area.insert("name", areasQuery.value(1).toString());
        area.insert("isDraft", areasQuery.value(2).toBool());
        area.insert("points", points);
        areas.append(area);
    }
    return areas;
}

int DatabaseManager::createHuntingArea(const QString &name, const QVariantList &values)
{
    QList<QGeoCoordinate> points;
    if (!verticesFromVariantList(values, &points) || points.size() < 3) {
        qWarning() << "A hunting area requires at least three vertices";
        return -1;
    }

    const QString trimmedName = name.trimmed();
    if (trimmedName.isEmpty()) {
        qWarning() << "A hunting area requires a name";
        return -1;
    }
    if (!m_db.transaction()) {
        qWarning() << "Failed to begin hunting area transaction:" << m_db.lastError().text();
        return -1;
    }

    QSqlQuery areaQuery(m_db);
    areaQuery.prepare("INSERT INTO hunting_areas (name, created_at) VALUES (?, ?)");
    areaQuery.addBindValue(trimmedName);
    areaQuery.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODate));
    if (!areaQuery.exec()) {
        qWarning() << "Failed to create hunting area:" << areaQuery.lastError().text();
        m_db.rollback();
        return -1;
    }
    const int areaId = areaQuery.lastInsertId().toInt();
    QSqlQuery vertexQuery(m_db);
    vertexQuery.prepare("INSERT INTO hunting_area_vertices "
                        "(area_id, vertex_index, lat, lon) VALUES (?, ?, ?, ?)");
    for (qsizetype index = 0; index < points.size(); ++index) {
        vertexQuery.bindValue(0, areaId);
        vertexQuery.bindValue(1, index);
        vertexQuery.bindValue(2, points.at(index).latitude());
        vertexQuery.bindValue(3, points.at(index).longitude());
        if (!vertexQuery.exec()) {
            qWarning() << "Failed to create hunting area vertex:"
                       << vertexQuery.lastError().text();
            m_db.rollback();
            return -1;
        }
    }
    if (!m_db.commit()) {
        qWarning() << "Failed to commit hunting area:" << m_db.lastError().text();
        return -1;
    }
    emit huntingAreasChanged();
    return areaId;
}

int DatabaseManager::createHuntingAreaDraft(const QString &name)
{
    const QString trimmedName = name.trimmed();
    if (trimmedName.isEmpty()) {
        qWarning() << "A hunting area draft requires a name";
        return -1;
    }

    QSqlQuery query(m_db);
    query.prepare("INSERT INTO hunting_areas (name, created_at, is_draft) "
                  "VALUES (?, ?, 1)");
    query.addBindValue(trimmedName);
    query.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODate));
    if (!query.exec()) {
        qWarning() << "Failed to create hunting area draft:" << query.lastError().text();
        return -1;
    }

    const int areaId = query.lastInsertId().toInt();
    emit huntingAreasChanged();
    return areaId;
}

bool DatabaseManager::updateHuntingAreaDraftVertices(int areaId,
                                                     const QVariantList &values)
{
    QList<QGeoCoordinate> points;
    if (areaId < 1 || !verticesFromVariantList(values, &points))
        return false;
    if (!m_db.transaction()) {
        qWarning() << "Failed to begin hunting area draft update:"
                   << m_db.lastError().text();
        return false;
    }

    QSqlQuery draftQuery(m_db);
    draftQuery.prepare("SELECT 1 FROM hunting_areas WHERE id = ? AND is_draft = 1");
    draftQuery.addBindValue(areaId);
    if (!draftQuery.exec() || !draftQuery.next()) {
        qWarning() << "Hunting area draft does not exist:" << areaId;
        m_db.rollback();
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare("DELETE FROM hunting_area_vertices WHERE area_id = ?");
    query.addBindValue(areaId);
    if (!query.exec()) {
        qWarning() << "Failed to remove hunting area draft vertices:"
                   << query.lastError().text();
        m_db.rollback();
        return false;
    }

    query.prepare("INSERT INTO hunting_area_vertices "
                  "(area_id, vertex_index, lat, lon) VALUES (?, ?, ?, ?)");
    for (qsizetype index = 0; index < points.size(); ++index) {
        query.bindValue(0, areaId);
        query.bindValue(1, index);
        query.bindValue(2, points.at(index).latitude());
        query.bindValue(3, points.at(index).longitude());
        if (!query.exec()) {
            qWarning() << "Failed to update hunting area draft vertex:"
                       << query.lastError().text();
            m_db.rollback();
            return false;
        }
    }
    if (!m_db.commit()) {
        qWarning() << "Failed to commit hunting area draft:" << m_db.lastError().text();
        return false;
    }
    emit huntingAreasChanged();
    return true;
}

bool DatabaseManager::finishHuntingAreaDraft(int areaId, const QString &name,
                                             const QVariantList &values)
{
    QList<QGeoCoordinate> points;
    const QString trimmedName = name.trimmed();
    if (areaId < 1 || trimmedName.isEmpty() || !verticesFromVariantList(values, &points)
        || points.size() < 3) {
        qWarning() << "A finished hunting area requires a name and three vertices";
        return false;
    }
    if (!updateHuntingAreaDraftVertices(areaId, values))
        return false;

    QSqlQuery query(m_db);
    query.prepare("UPDATE hunting_areas SET name = ?, is_draft = 0 "
                  "WHERE id = ? AND is_draft = 1");
    query.addBindValue(trimmedName);
    query.addBindValue(areaId);
    if (!query.exec() || query.numRowsAffected() != 1) {
        qWarning() << "Failed to finish hunting area draft:" << query.lastError().text();
        return false;
    }
    emit huntingAreasChanged();
    return true;
}

bool DatabaseManager::updateHuntingAreaVertices(int areaId, const QVariantList &values)
{
    QList<QGeoCoordinate> points;
    if (areaId < 1 || !verticesFromVariantList(values, &points) || points.size() < 3) {
        qWarning() << "A hunting area requires at least three vertices";
        return false;
    }
    if (!m_db.transaction()) {
        qWarning() << "Failed to begin hunting area update:" << m_db.lastError().text();
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare("DELETE FROM hunting_area_vertices WHERE area_id = ?");
    query.addBindValue(areaId);
    if (!query.exec()) {
        qWarning() << "Failed to remove hunting area vertices:" << query.lastError().text();
        m_db.rollback();
        return false;
    }
    if (query.numRowsAffected() == 0) {
        QSqlQuery existsQuery(m_db);
        existsQuery.prepare("SELECT 1 FROM hunting_areas WHERE id = ?");
        existsQuery.addBindValue(areaId);
        if (!existsQuery.exec() || !existsQuery.next()) {
            qWarning() << "Hunting area does not exist:" << areaId;
            m_db.rollback();
            return false;
        }
    }
    query.prepare("INSERT INTO hunting_area_vertices "
                  "(area_id, vertex_index, lat, lon) VALUES (?, ?, ?, ?)");
    for (qsizetype index = 0; index < points.size(); ++index) {
        query.bindValue(0, areaId);
        query.bindValue(1, index);
        query.bindValue(2, points.at(index).latitude());
        query.bindValue(3, points.at(index).longitude());
        if (!query.exec()) {
            qWarning() << "Failed to update hunting area vertex:" << query.lastError().text();
            m_db.rollback();
            return false;
        }
    }
    if (!m_db.commit()) {
        qWarning() << "Failed to commit hunting area update:" << m_db.lastError().text();
        return false;
    }
    emit huntingAreasChanged();
    return true;
}

bool DatabaseManager::deleteHuntingArea(int areaId)
{
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM hunting_areas WHERE id = ?");
    query.addBindValue(areaId);
    if (!query.exec()) {
        qWarning() << "Failed to delete hunting area:" << query.lastError().text();
        return false;
    }
    if (query.numRowsAffected() == 0) {
        qWarning() << "Hunting area does not exist:" << areaId;
        return false;
    }
    emit huntingAreasChanged();
    return true;
}
