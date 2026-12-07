#include "traildensityworker.hpp"

#include <QDateTime>
#include <QHash>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QThread>
#include <QVariant>
#include <QtMath>

namespace {
constexpr int algorithmVersion = 2;

struct CellContribution {
    int cellX = 0;
    int cellY = 0;
    double latitudeSum = 0;
    double longitudeSum = 0;
    int sampleCount = 0;
    int visitCount = 0;
    QString firstSeen;
    QString lastSeen;
};

QString cellKey(int cellX, int cellY)
{
    return QString::number(cellX) + ':' + QString::number(cellY);
}

bool readConfig(QSqlDatabase &database,
                int &clusterSizeMeters,
                int &minimumSessions,
                int &minimumPoints,
                double &referenceLatitude)
{
    QSqlQuery query(database);
    if (!query.exec(
            "SELECT cluster_size_meters, minimum_sessions, minimum_points, "
            "reference_latitude "
            "FROM trail_density_config WHERE id = 1")
        || !query.next()) {
        return false;
    }

    clusterSizeMeters = query.value(0).toInt();
    minimumSessions = query.value(1).toInt();
    minimumPoints = query.value(2).toInt();
    referenceLatitude = query.value(3).toDouble();
    return true;
}

bool calculateReferenceLatitude(QSqlDatabase &database,
                                int minimumPoints,
                                double &latitude)
{
    QSqlQuery query(database);
    if (!query.exec(
            "SELECT AVG(lat) FROM trail_points "
            "WHERE session_id IN ("
            "SELECT sessions.id FROM sessions "
            "JOIN trail_points points "
            "ON points.session_id = sessions.id "
            "WHERE sessions.ended_at IS NOT NULL "
            "GROUP BY sessions.id "
            "HAVING COUNT(points.id) >= "
            + QString::number(minimumPoints)
            + ")")
        || !query.next()
        || query.value(0).isNull()) {
        return false;
    }

    latitude = query.value(0).toDouble();
    return true;
}

bool processSession(QSqlDatabase &database,
                    int sessionId,
                    double metersPerLongitudeDegree,
                    double metersPerLatitudeDegree,
                    int clusterSizeMeters)
{
    QSqlQuery pointsQuery(database);
    pointsQuery.prepare(
        "SELECT lat, lon, timestamp "
        "FROM trail_points WHERE session_id = ? "
        "ORDER BY timestamp ASC, id ASC");
    pointsQuery.addBindValue(sessionId);
    if (!pointsQuery.exec())
        return false;

    QHash<QString, CellContribution> contributions;
    QString previousKey;
    while (pointsQuery.next()) {
        const double latitude = pointsQuery.value(0).toDouble();
        const double longitude = pointsQuery.value(1).toDouble();
        const QString timestamp = pointsQuery.value(2).toString();
        const int cellX = qFloor(
            longitude * metersPerLongitudeDegree / clusterSizeMeters);
        const int cellY = qFloor(
            latitude * metersPerLatitudeDegree / clusterSizeMeters);
        const QString key = cellKey(cellX, cellY);

        CellContribution &cell = contributions[key];
        cell.cellX = cellX;
        cell.cellY = cellY;
        cell.latitudeSum += latitude;
        cell.longitudeSum += longitude;
        ++cell.sampleCount;
        if (cell.firstSeen.isEmpty())
            cell.firstSeen = timestamp;
        cell.lastSeen = timestamp;
        if (key != previousKey) {
            ++cell.visitCount;
            previousKey = key;
        }
    }

    for (const CellContribution &contribution : contributions) {
        QSqlQuery existingSession(database);
        existingSession.prepare(
            "SELECT 1 FROM trail_density_cell_sessions "
            "WHERE cell_x = ? AND cell_y = ? AND session_id = ?");
        existingSession.addBindValue(contribution.cellX);
        existingSession.addBindValue(contribution.cellY);
        existingSession.addBindValue(sessionId);
        if (!existingSession.exec())
            return false;
        if (existingSession.next())
            continue;

        QSqlQuery cellQuery(database);
        cellQuery.prepare(
            "SELECT latitude, longitude, sample_count, visit_count, "
            "distinct_session_count, first_seen, last_seen "
            "FROM trail_density_cells WHERE cell_x = ? AND cell_y = ?");
        cellQuery.addBindValue(contribution.cellX);
        cellQuery.addBindValue(contribution.cellY);
        if (!cellQuery.exec())
            return false;

        const double contributionLatitude =
            contribution.latitudeSum / contribution.sampleCount;
        const double contributionLongitude =
            contribution.longitudeSum / contribution.sampleCount;
        if (cellQuery.next()) {
            const int oldSampleCount = cellQuery.value(2).toInt();
            const int totalSampleCount =
                oldSampleCount + contribution.sampleCount;
            const double latitude =
                (cellQuery.value(0).toDouble() * oldSampleCount
                 + contributionLatitude * contribution.sampleCount)
                / totalSampleCount;
            const double longitude =
                (cellQuery.value(1).toDouble() * oldSampleCount
                 + contributionLongitude * contribution.sampleCount)
                / totalSampleCount;

            QSqlQuery update(database);
            update.prepare(
                "UPDATE trail_density_cells SET "
                "latitude = ?, longitude = ?, sample_count = ?, "
                "visit_count = visit_count + ?, "
                "distinct_session_count = distinct_session_count + 1, "
                "first_seen = MIN(first_seen, ?), "
                "last_seen = MAX(last_seen, ?) "
                "WHERE cell_x = ? AND cell_y = ?");
            update.addBindValue(latitude);
            update.addBindValue(longitude);
            update.addBindValue(totalSampleCount);
            update.addBindValue(contribution.visitCount);
            update.addBindValue(contribution.firstSeen);
            update.addBindValue(contribution.lastSeen);
            update.addBindValue(contribution.cellX);
            update.addBindValue(contribution.cellY);
            if (!update.exec())
                return false;
        } else {
            QSqlQuery insert(database);
            insert.prepare(
                "INSERT INTO trail_density_cells ("
                "cell_x, cell_y, latitude, longitude, sample_count, "
                "visit_count, distinct_session_count, first_seen, last_seen) "
                "VALUES (?, ?, ?, ?, ?, ?, 1, ?, ?)");
            insert.addBindValue(contribution.cellX);
            insert.addBindValue(contribution.cellY);
            insert.addBindValue(contributionLatitude);
            insert.addBindValue(contributionLongitude);
            insert.addBindValue(contribution.sampleCount);
            insert.addBindValue(contribution.visitCount);
            insert.addBindValue(contribution.firstSeen);
            insert.addBindValue(contribution.lastSeen);
            if (!insert.exec())
                return false;
        }

        QSqlQuery insertSession(database);
        insertSession.prepare(
            "INSERT INTO trail_density_cell_sessions "
            "(cell_x, cell_y, session_id, visit_count) VALUES (?, ?, ?, ?)");
        insertSession.addBindValue(contribution.cellX);
        insertSession.addBindValue(contribution.cellY);
        insertSession.addBindValue(sessionId);
        insertSession.addBindValue(contribution.visitCount);
        if (!insertSession.exec())
            return false;
    }

    QSqlQuery markProcessed(database);
    markProcessed.prepare(
        "INSERT INTO trail_density_processed_sessions "
        "(session_id, processed_at) VALUES (?, ?)");
    markProcessed.addBindValue(sessionId);
    markProcessed.addBindValue(QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    return markProcessed.exec();
}
}

void TrailDensityWorker::recalculate(const QString &databasePath,
                                     int clusterSizeMeters,
                                     int minimumSessions,
                                     int minimumPoints)
{
    process(databasePath, clusterSizeMeters, minimumSessions, minimumPoints, true);
}

void TrailDensityWorker::updateIncrementally(const QString &databasePath)
{
    process(databasePath, 0, 0, 0, false);
}

void TrailDensityWorker::process(const QString &databasePath,
                                 int clusterSizeMeters,
                                 int minimumSessions,
                                 int minimumPoints,
                                 bool clearExisting)
{
    Q_UNUSED(minimumSessions)

    const QString connectionName =
        QString("trail-density-%1").arg(reinterpret_cast<quintptr>(QThread::currentThreadId()));
    QSqlDatabase database = QSqlDatabase::addDatabase("QSQLITE", connectionName);
    database.setDatabaseName(databasePath);
    if (!database.open()) {
        emit failed("Failed to open heatmap database: "
                    + database.lastError().text());
        QSqlDatabase::removeDatabase(connectionName);
        return;
    }

    int storedClusterSize = 0;
    int storedMinimumSessions = 0;
    int storedMinimumPoints = 0;
    double referenceLatitude = 0;
    if (!clearExisting
        && !readConfig(database,
                       storedClusterSize,
                       storedMinimumSessions,
                       storedMinimumPoints,
                       referenceLatitude)) {
        emit failed("Failed to read heatmap configuration: "
                    + database.lastError().text());
        database.close();
        QSqlDatabase::removeDatabase(connectionName);
        return;
    }
    if (!clearExisting)
        clusterSizeMeters = storedClusterSize;
    if (!clearExisting)
        minimumSessions = storedMinimumSessions;
    if (!clearExisting)
        minimumPoints = storedMinimumPoints;

    if (clearExisting) {
        if (!database.transaction()) {
            emit failed("Failed to start heatmap recalculation transaction");
            database.close();
            QSqlDatabase::removeDatabase(connectionName);
            return;
        }
        QSqlQuery clear(database);
        if (!clear.exec("DELETE FROM trail_density_cell_sessions")
            || !clear.exec("DELETE FROM trail_density_cells")
            || !clear.exec("DELETE FROM trail_density_processed_sessions")) {
            emit failed("Failed to clear old heatmap data: "
                        + clear.lastError().text());
            database.rollback();
            database.close();
            QSqlDatabase::removeDatabase(connectionName);
            return;
        }
        if (!calculateReferenceLatitude(database, minimumPoints, referenceLatitude))
            referenceLatitude = 0;
    } else if (referenceLatitude == 0) {
        calculateReferenceLatitude(database, minimumPoints, referenceLatitude);
    }

    QSqlQuery sessionsQuery(database);
    if (!sessionsQuery.exec(
            "SELECT sessions.id FROM sessions "
            "WHERE sessions.ended_at IS NOT NULL "
            "AND (SELECT COUNT(*) FROM trail_points "
            "     WHERE trail_points.session_id = sessions.id) >= "
            + QString::number(minimumPoints)
            + " "
            "AND NOT EXISTS ("
            "SELECT 1 FROM trail_density_processed_sessions processed "
            "WHERE processed.session_id = sessions.id) "
            "ORDER BY sessions.id")) {
        emit failed("Failed to find completed sessions: "
                    + sessionsQuery.lastError().text());
        if (clearExisting)
            database.rollback();
        database.close();
        QSqlDatabase::removeDatabase(connectionName);
        return;
    }

    QList<int> sessionIds;
    while (sessionsQuery.next())
        sessionIds.append(sessionsQuery.value(0).toInt());

    const double metersPerLongitudeDegree =
        111320.0 * qCos(qDegreesToRadians(referenceLatitude));
    const double metersPerLatitudeDegree = 110540.0;
    const int totalSessions = sessionIds.size();
    int processedSessions = 0;
    for (const int sessionId : sessionIds) {
        if (!processSession(database,
                            sessionId,
                            metersPerLongitudeDegree,
                            metersPerLatitudeDegree,
                            clusterSizeMeters)) {
            emit failed("Failed to process session " + QString::number(sessionId));
            if (clearExisting)
                database.rollback();
            database.close();
            QSqlDatabase::removeDatabase(connectionName);
            return;
        }
        emit progressChanged(++processedSessions, totalSessions);
    }

    QSqlQuery updateConfig(database);
    updateConfig.prepare(
        "UPDATE trail_density_config SET "
        "cluster_size_meters = ?, minimum_sessions = ?, minimum_points = ?, "
        "algorithm_version = ?, reference_latitude = ?, updated_at = ? "
        "WHERE id = 1");
    updateConfig.addBindValue(clusterSizeMeters);
    updateConfig.addBindValue(minimumSessions);
    updateConfig.addBindValue(minimumPoints);
    updateConfig.addBindValue(algorithmVersion);
    updateConfig.addBindValue(referenceLatitude);
    updateConfig.addBindValue(QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    if (!updateConfig.exec()) {
        emit failed("Failed to save heatmap configuration: "
                    + updateConfig.lastError().text());
        if (clearExisting)
            database.rollback();
        database.close();
        QSqlDatabase::removeDatabase(connectionName);
        return;
    }

    if (clearExisting && !database.commit()) {
        emit failed("Failed to commit heatmap recalculation: "
                    + database.lastError().text());
        database.close();
        QSqlDatabase::removeDatabase(connectionName);
        return;
    }

    database.close();
    QSqlDatabase::removeDatabase(connectionName);
    emit finished();
}
