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
    QGeoCoordinate focusCoordinate() const;

    Q_INVOKABLE bool loadFile(const QUrl &fileUrl);
    Q_INVOKABLE void setDateRange(const QString &fromText, const QString &tillText);
    Q_INVOKABLE void setSelected(int row, bool selected);
    Q_INVOKABLE void selectAll(bool selected);

public slots:
    void setMinimumPoints(int minimumPoints);

signals:
    void trackCountChanged();
    void minimumPointsChanged();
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
        bool selected = false;
    };

    static QDateTime parseExportTimestamp(const QString &text);
    static QDateTime parseLocalInput(const QString &text);

    void rebuildVisibleTracks(const QDateTime &fromUtc, const QDateTime &tillUtc);
    void setError(const QString &message);

    QVector<Track> m_allTracks;
    QVector<Track> m_visibleTracks;
    int m_minimumPoints = 250;
    QDateTime m_fromUtc;
    QDateTime m_tillUtc;
    QGeoCoordinate m_focusCoordinate;
    QString m_loadError;
};
