#include "trailviewermodel.hpp"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QHash>
#include <QSettings>
#include <QSet>
#include <QtMath>

#include <cmath>

TrailViewerModel::TrailViewerModel(QObject *parent)
    : QAbstractListModel(parent)
{
    const QSettings settings;
    m_minimumPoints = qMax(
        1, settings.value("trailViewer/minimumPoints", 250).toInt());
}

int TrailViewerModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_visibleTracks.size();
}

QVariant TrailViewerModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_visibleTracks.size())
        return {};

    const Track &track = m_visibleTracks.at(index.row());
    switch (role) {
    case TrackIdRole:
        return track.id;
    case LabelRole:
        return QString("#%1 - %2").arg(track.id).arg(track.startedAt);
    case PointCountRole:
        return track.visiblePoints.size();
    case SelectedRole:
        return track.selected;
    case PointsRole: {
        QVariantList points;
        points.reserve(track.visiblePoints.size());
        for (const Point &point : track.visiblePoints)
            points.append(QVariant::fromValue(point.coordinate));
        return points;
    }
    default:
        return {};
    }
}

QHash<int, QByteArray> TrailViewerModel::roleNames() const
{
    return {
        { TrackIdRole, "trackId" },
        { LabelRole, "label" },
        { PointCountRole, "pointCount" },
        { SelectedRole, "selected" },
        { PointsRole, "points" }
    };
}

int TrailViewerModel::trackCount() const
{
    return m_visibleTracks.size();
}

int TrailViewerModel::minimumPoints() const
{
    return m_minimumPoints;
}

int TrailViewerModel::clusterSizeMeters() const
{
    return m_clusterSizeMeters;
}

int TrailViewerModel::minimumClusterSessions() const
{
    return m_minimumClusterSessions;
}

bool TrailViewerModel::recalculationNeeded() const
{
    return m_recalculationNeeded;
}

QVariantList TrailViewerModel::clusters() const
{
    return m_clusters;
}

QGeoCoordinate TrailViewerModel::focusCoordinate() const
{
    return m_focusCoordinate;
}

QDateTime TrailViewerModel::parseExportTimestamp(const QString &text)
{
    QString value = text.trimmed();
    const bool hasZone = value.endsWith('Z')
                         || value.contains('+', Qt::CaseInsensitive)
                         || (value.lastIndexOf('-') > value.indexOf('T'));
    if (!hasZone)
        value.append('Z');

    QDateTime result = QDateTime::fromString(value, Qt::ISODate);
    if (result.isValid())
        result = result.toUTC();
    return result;
}

QDateTime TrailViewerModel::parseLocalInput(const QString &text)
{
    if (text.trimmed().isEmpty())
        return {};

    QDateTime result = QDateTime::fromString(text.trimmed(), "yyyy-MM-dd HH:mm");
    if (!result.isValid())
        result = QDateTime::fromString(text.trimmed(), Qt::ISODate);
    if (!result.isValid())
        return {};

    result.setTimeSpec(Qt::LocalTime);
    return result.toUTC();
}

bool TrailViewerModel::loadFile(const QUrl &fileUrl)
{
    const QString filePath = fileUrl.isLocalFile() ? fileUrl.toLocalFile()
                                                   : fileUrl.toString();
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        setError("Could not open track export: " + file.errorString());
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        setError("Invalid track export JSON: " + parseError.errorString());
        return false;
    }

    QVector<Track> loadedTracks;
    const QJsonArray tracks = document.object().value("tracks").toArray();
    for (const QJsonValue &trackValue : tracks) {
        const QJsonObject trackObject = trackValue.toObject();
        Track track;
        track.id = trackObject.value("id").toInt(-1);
        track.finished = !trackObject.value("endedAt").isNull();
        const QString startedAtText = trackObject.value("startedAt").toString();
        const QDateTime startedAt = parseExportTimestamp(startedAtText);
        track.startedAt = startedAt.isValid()
                              ? startedAt.toLocalTime().toString("yyyy-MM-dd HH:mm")
                              : startedAtText;

        const QJsonArray points = trackObject.value("points").toArray();
        for (const QJsonValue &pointValue : points) {
            const QJsonObject pointObject = pointValue.toObject();
            const QGeoCoordinate coordinate(
                pointObject.value("latitude").toDouble(),
                pointObject.value("longitude").toDouble());
            const QDateTime timestamp =
                parseExportTimestamp(pointObject.value("timestamp").toString());
            if (!coordinate.isValid() || !timestamp.isValid())
                continue;
            track.points.append({ coordinate, timestamp });
        }
        loadedTracks.append(std::move(track));
    }

    m_allTracks = std::move(loadedTracks);
    setError({});
    recalculateClusters();
    setDateRange({}, {});
    return true;
}

void TrailViewerModel::setDateRange(const QString &fromText, const QString &tillText)
{
    const QDateTime fromUtc = parseLocalInput(fromText);
    const QDateTime tillUtc = parseLocalInput(tillText);
    if ((!fromText.trimmed().isEmpty() && !fromUtc.isValid())
        || (!tillText.trimmed().isEmpty() && !tillUtc.isValid())) {
        setError("Dates must use YYYY-MM-DD HH:MM.");
        return;
    }

    if (fromUtc.isValid() && tillUtc.isValid() && fromUtc > tillUtc) {
        setError("The From date must be before the Till date.");
        return;
    }

    setError({});
    m_fromUtc = fromUtc;
    m_tillUtc = tillUtc;
    rebuildVisibleTracks(m_fromUtc, m_tillUtc);
}

void TrailViewerModel::setSelected(int row, bool selected)
{
    if (row < 0 || row >= m_visibleTracks.size())
        return;
    m_visibleTracks[row].selected = selected;
    emit dataChanged(index(row), index(row), { SelectedRole });
}

void TrailViewerModel::selectAll(bool selected)
{
    for (Track &track : m_visibleTracks)
        track.selected = selected;
    if (!m_visibleTracks.isEmpty())
        emit dataChanged(index(0), index(m_visibleTracks.size() - 1), { SelectedRole });
}

void TrailViewerModel::setMinimumPoints(int minimumPoints)
{
    minimumPoints = qMax(1, minimumPoints);
    if (m_minimumPoints == minimumPoints)
        return;

    m_minimumPoints = minimumPoints;
    QSettings settings;
    settings.setValue("trailViewer/minimumPoints", m_minimumPoints);
    emit minimumPointsChanged();
    rebuildVisibleTracks(m_fromUtc, m_tillUtc);
    if (!m_recalculationNeeded) {
        m_recalculationNeeded = true;
        emit recalculationNeededChanged();
    }
}

void TrailViewerModel::setClusterSizeMeters(int clusterSizeMeters)
{
    clusterSizeMeters = qBound(5, clusterSizeMeters, 500);
    if (m_clusterSizeMeters == clusterSizeMeters)
        return;
    m_clusterSizeMeters = clusterSizeMeters;
    emit clusterSizeMetersChanged();
    if (!m_recalculationNeeded) {
        m_recalculationNeeded = true;
        emit recalculationNeededChanged();
    }
}

void TrailViewerModel::setMinimumClusterSessions(int minimumClusterSessions)
{
    minimumClusterSessions = qMax(1, minimumClusterSessions);
    if (m_minimumClusterSessions == minimumClusterSessions)
        return;
    m_minimumClusterSessions = minimumClusterSessions;
    emit minimumClusterSessionsChanged();
    if (!m_recalculationNeeded) {
        m_recalculationNeeded = true;
        emit recalculationNeededChanged();
    }
}

void TrailViewerModel::recalculateClusters()
{
    struct Accumulator {
        int cellX = 0;
        int cellY = 0;
        double latitude = 0;
        double longitude = 0;
        int pointCount = 0;
        int visitCount = 0;
        QSet<int> sessions;
    };

    double latitudeSum = 0;
    int coordinateCount = 0;
    for (const Track &track : m_allTracks) {
        if (!track.finished || track.points.size() < m_minimumPoints)
            continue;
        for (const Point &point : track.points) {
            latitudeSum += point.coordinate.latitude();
            ++coordinateCount;
        }
    }
    if (coordinateCount == 0) {
        if (!m_clusters.isEmpty()) {
            m_clusters.clear();
            emit clustersChanged();
        }
        if (m_recalculationNeeded) {
            m_recalculationNeeded = false;
            emit recalculationNeededChanged();
        }
        return;
    }

    const double referenceLatitude = latitudeSum / coordinateCount;
    const double metersPerLongitudeDegree =
        111320.0 * std::cos(qDegreesToRadians(referenceLatitude));
    const double metersPerLatitudeDegree = 110540.0;
    const double cellSize = m_clusterSizeMeters;
    QHash<QString, Accumulator> cells;

    for (const Track &track : m_allTracks) {
        if (!track.finished || track.points.size() < m_minimumPoints)
            continue;

        QString previousKey;
        for (const Point &point : track.points) {
            const int cellX = qFloor(
                point.coordinate.longitude() * metersPerLongitudeDegree / cellSize);
            const int cellY = qFloor(
                point.coordinate.latitude() * metersPerLatitudeDegree / cellSize);
            const QString key = QString::number(cellX) + ":" + QString::number(cellY);
            Accumulator &cell = cells[key];
            cell.cellX = cellX;
            cell.cellY = cellY;
            cell.latitude += point.coordinate.latitude();
            cell.longitude += point.coordinate.longitude();
            ++cell.pointCount;
            cell.sessions.insert(track.id);
            if (key != previousKey) {
                ++cell.visitCount;
                previousKey = key;
            }
        }
    }

    int maximumSessionCount = m_minimumClusterSessions;
    for (const Accumulator &cell : cells) {
        if (cell.sessions.size() >= m_minimumClusterSessions)
            maximumSessionCount = qMax(maximumSessionCount, cell.sessions.size());
    }

    QVariantList calculatedClusters;
    for (const Accumulator &cell : cells) {
        const int sessionCount = cell.sessions.size();
        if (sessionCount < m_minimumClusterSessions)
            continue;

        const double normalized =
            maximumSessionCount == m_minimumClusterSessions
                ? 0.0
                : std::log(static_cast<double>(sessionCount)
                           / m_minimumClusterSessions)
                    / std::log(static_cast<double>(maximumSessionCount)
                               / m_minimumClusterSessions);
        calculatedClusters.append(QVariantMap{
            { "cellX", cell.cellX },
            { "cellY", cell.cellY },
            { "latitude", cell.latitude / cell.pointCount },
            { "longitude", cell.longitude / cell.pointCount },
            { "sessionCount", sessionCount },
            { "visitCount", cell.visitCount },
            { "category", qMin(4, qFloor(normalized * 5.0)) },
            { "cellSizeMeters", m_clusterSizeMeters },
            { "referenceLatitude", referenceLatitude }
        });
    }

    m_clusters = std::move(calculatedClusters);
    emit clustersChanged();
    if (m_recalculationNeeded) {
        m_recalculationNeeded = false;
        emit recalculationNeededChanged();
    }
}

void TrailViewerModel::rebuildVisibleTracks(const QDateTime &fromUtc,
                                             const QDateTime &tillUtc)
{
    QHash<int, bool> selectedById;
    for (const Track &track : m_visibleTracks)
        selectedById.insert(track.id, track.selected);

    QVector<Track> filteredTracks;
    for (const Track &sourceTrack : m_allTracks) {
        Track track = sourceTrack;
        track.visiblePoints.clear();
        track.selected = selectedById.value(track.id, false);

        for (const Point &point : sourceTrack.points) {
            if (fromUtc.isValid() && point.timestampUtc < fromUtc)
                continue;
            if (tillUtc.isValid() && point.timestampUtc > tillUtc)
                continue;
            track.visiblePoints.append(point);
        }

        if (track.visiblePoints.size() >= m_minimumPoints)
            filteredTracks.append(std::move(track));
    }

    beginResetModel();
    m_visibleTracks = std::move(filteredTracks);
    endResetModel();

    QGeoCoordinate focus;
    if (!m_visibleTracks.isEmpty() && !m_visibleTracks.first().visiblePoints.isEmpty())
        focus = m_visibleTracks.first().visiblePoints.first().coordinate;
    if (focus != m_focusCoordinate) {
        m_focusCoordinate = focus;
        emit focusCoordinateChanged();
    }
    emit trackCountChanged();
}

void TrailViewerModel::setError(const QString &message)
{
    if (m_loadError == message)
        return;
    m_loadError = message;
    emit loadErrorChanged();
    if (!message.isEmpty())
        emit loadError(message);
}
