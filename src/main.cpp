#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <memory>

#include "frontend/spectrogram_viewer.h"

int main(int argc, char *argv[])
{

    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;

    // Spectrogram Viewer handles calculating info related to the recording.
    SpectrogramViewer* specViewer = new SpectrogramViewer(&app);

    // Expose backend to QML if needed for other calls
    engine.rootContext()->setContextProperty("specViewer", specViewer);

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("BurstRF", "Main");

    return app.exec();
}
