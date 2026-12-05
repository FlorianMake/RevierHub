#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "trailviewermodel.hpp"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setOrganizationName("RevierHub");
    app.setApplicationName("RevierHub Trail Viewer");

    TrailViewerModel model;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("viewerModel", &model);
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("TrailViewer", "TrailViewer");
    return app.exec();
}
