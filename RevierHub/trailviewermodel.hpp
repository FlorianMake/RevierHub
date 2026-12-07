#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QGeoCoordinate>
#include <QUrl>
#include <QVector>

class TrailViewerModel final : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int trackCount READ trackCount NOTIFY trackCountChanged)
    Q_PROPERTY(int minimumPoints READ minimumPoints WRITE setMinimumPoints
               NOTIFY minimumPointsChanged)
    Q_PROPERTY(int clusterSizeMeters READ clusterSizeMeters
               WRITE setClusterSizeMeters NOTIFY clusterSizeMetersChanged)
    Q_PROPERTY(int minimumClusterSessions READ minimumClusterSessions
               WRITE setMinimumClusterSessions
               NOTIFY minimumClusterSessionsChanged)
    Q_PROPERTY(bool recalculationNeeded READ recalculationNeeded
               NOTIFY recalculationNeededChanged)
    Q_PROPERTY(QVariantList clusters READ clusters NOTIFY clustersChanged)
    Q_PROPERTY(QGeoCoordinate focusCoordinate READ focusCoordinate
               NOTIFY focusCoordinateChanged)

public:
    enum Roles {
        TrackIdRole = Qt::UserRole + 1,
        LabelRole,
        PointCountRole,
        SelectedRole,
        PointsRole
    };

    explicit TrailViewerModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int trackCount() const;
    int minimumPoints() const;
    int clusterSizeMeters() const;
    int minimumClusterSessions() const;
    bool recalculationNeeded() const;
    QVariantList clusters() const;
    QGeoCoordinate focusCoordinate() const;

    Q_INVOKABLE bool loadFile(const QUrl &fileUrl);
    Q_INVOKABLE void setDateRange(const QString &fromText, const QString &tillText);
    Q_INVOKABLE void setSelected(int row, bool selected);
    Q_INVOKABLE void selectAll(bool selected);
    Q_INVOKABLE void recalculateClusters();

public slots:
    void setMinimumPoints(int minimumPoints);
    void setClusterSizeMeters(int clusterSizeMeters);
    void setMinimumClusterSessions(int minimumClusterSessions);

signals:
    void trackCountChanged();
    void minimumPointsChanged();
    void clusterSizeMetersChanged();
    void minimumClusterSessionsChanged();
    void recalculationNeededChanged();
    void clustersChanged();
    void focusCoordinateChanged();
    void loadErrorChanged();
    void loadError(const QString &message);

private:
    struct Point {
        QGeoCoordinate coordinate;
        QDateTime timestampUtc;
    };

    struct Track {
        int id = -1;
        QString startedAt;
        QVector<Point> points;
        QVector<Point> visiblePoints;
        bool finished = true;
        bool selected = false;
    };

    static QDateTime parseExportTimestamp(const QString &text);
    static QDateTime parseLocalInput(const QString &text);

    void rebuildVisibleTracks(const QDateTime &fromUtc, const QDateTime &tillUtc);
    void setError(const QString &message);

    QVector<Track> m_allTracks;
    QVector<Track> m_visibleTracks;
    int m_minimumPoints = 250;
    int m_clusterSizeMeters = 35;
    int m_minimumClusterSessions = 2;
    bool m_recalculationNeeded = false;
    QDateTime m_fromUtc;
    QDateTime m_tillUtc;
    QVariantList m_clusters;
    QGeoCoordinate m_focusCoordinate;
    QString m_loadError;
};
