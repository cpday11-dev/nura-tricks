#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QUrl>

#include "backend.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QCoreApplication::setOrganizationName(QStringLiteral("Nura"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("nura.eco"));
    QCoreApplication::setApplicationName(QStringLiteral("nura-tricks"));
    QCoreApplication::setApplicationVersion(QStringLiteral("1.1.0"));

    QGuiApplication::setApplicationDisplayName(QStringLiteral("Nura Tricks"));
    QGuiApplication::setDesktopFileName(QStringLiteral("eco.nura.Tricks"));
    app.setWindowIcon(QIcon(QStringLiteral(":/qt/qml/NuraTricks/eco.nura.Tricks.svg")));

    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(QStringLiteral("org.kde.breeze"));
    }

    TricksBackend backend;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("backend"), &backend);

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(1); },
        Qt::QueuedConnection
    );

    engine.load(QUrl(QStringLiteral("qrc:/qt/qml/NuraTricks/Main.qml")));
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }

    return app.exec();
}
