#include "session/recoveryController.h"
#include "session/worker.h"
#include "ui/uiFontSettings.h"
#include "ui/uiText.h"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>

int main(int argc, char* argv[])
{
    if (argc == 2 && QByteArray(argv[1]) == "--worker")
    {
        QCoreApplication application(argc, argv);

        return runWorker();
    }

    QGuiApplication application(argc, argv);

    QCoreApplication::setOrganizationName("CephFileRescue");
    QCoreApplication::setApplicationName("CephFileRescue");
    QCoreApplication::setApplicationVersion("0.1.0");
    QQuickStyle::setStyle("Basic");

    UiFontSettings fonts;
    RecoveryController recovery;
    QQmlApplicationEngine engine;

    engine.rootContext()->setContextProperty("uiText", &UiText::instance());
    engine.rootContext()->setContextProperty("uiFontSettings", &fonts);
    engine.rootContext()->setContextProperty("recovery", &recovery);
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &application,
        []
        {
            QCoreApplication::exit(1);
        },
        Qt::QueuedConnection);
    engine.loadFromModule("CephFileRescue", "Main");

    return application.exec();
}
