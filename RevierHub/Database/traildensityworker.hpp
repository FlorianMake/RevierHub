#pragma once

#include <QObject>
#include <QString>

class TrailDensityWorker final : public QObject
{
    Q_OBJECT

public slots:
    void recalculate(const QString &databasePath,
                     int clusterSizeMeters,
                     int minimumSessions,
                     int minimumPoints);
    void updateIncrementally(const QString &databasePath);

signals:
    void progressChanged(int processedSessions, int totalSessions);
    void finished();
    void failed(const QString &error);

private:
    void process(const QString &databasePath,
                 int clusterSizeMeters,
                 int minimumSessions,
                 int minimumPoints,
                 bool clearExisting);
};
