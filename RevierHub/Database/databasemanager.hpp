#ifndef DATABASEMANAGER_HPP
#define DATABASEMANAGER_HPP

#include <QObject>
#include <QSqlDatabase>
#include <QGeoCoordinate>
#include <QThread>
#include <QVariantList>

class TrailDensityWorker;

class DatabaseManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString lastExportError READ lastExportError NOTIFY lastExportErrorChanged)
    Q_PROPERTY(int trailClusterSizeMeters READ trailClusterSizeMeters
               WRITE setTrailClusterSizeMeters
               NOTIFY trailClusterSizeMetersChanged)
    Q_PROPERTY(int trailMinimumSessions READ trailMinimumSessions
               WRITE setTrailMinimumSessions
               NOTIFY trailMinimumSessionsChanged)
    Q_PROPERTY(int trailMinimumPoints READ trailMinimumPoints
               WRITE setTrailMinimumPoints
               NOTIFY trailMinimumPointsChanged)
    Q_PROPERTY(bool trailRecalculationNeeded READ trailRecalculationNeeded
               NOTIFY trailRecalculationNeededChanged)
    Q_PROPERTY(bool trailCalculationRunning READ trailCalculationRunning
               NOTIFY trailCalculationRunningChanged)
public:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager();

    bool init();

    // Sessions
    int startSession();
    void endSession(int sessionId);

    // Trail points
    void addTrailPoint(int sessionId, const QGeoCoordinate &coord,
                       double horizontalAccuracy, double dwellSeconds = 0);

    // Cleanup
    void deleteOlderThan(int days);

    // returns the current session id, if id<0 an error occured or you did just not start a session...
    const int currentSessionId() const { return m_currentSession; }

    int getTrailPoints();
    QList<QGeoCoordinate> getTrailPoints(int sessionId);
    Q_INVOKABLE QString exportTracks();
    QString lastExportError() const;
    int trailClusterSizeMeters() const;
    int trailMinimumSessions() const;
    int trailMinimumPoints() const;
    bool trailRecalculationNeeded() const;
    bool trailCalculationRunning() const;
    Q_INVOKABLE QVariantList trailDensityCells() const;
    Q_INVOKABLE void recalculateTrailDensity();
    Q_INVOKABLE void updateTrailDensityIncrementally();

public slots:
    void setTrailClusterSizeMeters(int value);
    void setTrailMinimumSessions(int value);
    void setTrailMinimumPoints(int value);

    Q_INVOKABLE QVariantList huntingAreas() const;
    Q_INVOKABLE int createHuntingArea(const QString &name, const QVariantList &points);
    Q_INVOKABLE int createHuntingAreaDraft(const QString &name);
    Q_INVOKABLE bool updateHuntingAreaDraftVertices(int areaId,
                                                    const QVariantList &points);
    Q_INVOKABLE bool finishHuntingAreaDraft(int areaId, const QString &name,
                                            const QVariantList &points);
    Q_INVOKABLE bool updateHuntingAreaVertices(int areaId, const QVariantList &points);
    Q_INVOKABLE bool deleteHuntingArea(int areaId);

signals:
    void huntingAreasChanged();
    void lastExportErrorChanged();
    void trailClusterSizeMetersChanged();
    void trailMinimumSessionsChanged();
    void trailMinimumPointsChanged();
    void trailRecalculationNeededChanged();
    void trailCalculationRunningChanged();
    void trailDensityProgressChanged(int processedSessions, int totalSessions);
    void trailDensityReady();
    void trailDensityError(const QString &error);

private slots:
    void onTrailDensityFinished();
    void onTrailDensityFailed(const QString &error);

private:
    QSqlDatabase m_db;
    QString m_databasePath;
    QThread m_trailDensityThread;
    TrailDensityWorker *m_trailDensityWorker = nullptr;
    int m_trailClusterSizeMeters = 35;
    int m_trailMinimumSessions = 2;
    int m_trailMinimumPoints = 250;
    int m_appliedTrailClusterSizeMeters = 35;
    int m_appliedTrailMinimumSessions = 2;
    int m_appliedTrailMinimumPoints = 250;
    bool m_trailCalculationRunning = false;
    bool m_trailRecalculationNeeded = false;
    bool m_runningFullTrailRecalculation = false;
    bool createTables();
    void loadTrailDensityConfiguration();
    void updateTrailRecalculationState();
    void setLastExportError(const QString &error);
    bool verticesFromVariantList(const QVariantList &values,
                                 QList<QGeoCoordinate> *points) const;
    int m_currentSession = -1;
    QString m_lastExportError;
};

#endif // DATABASEMANAGER_HPP
