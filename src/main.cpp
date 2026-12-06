#include <FelgoApplication>
#include <QApplication>
#include <QCoreApplication>
#include <QFontDatabase>
#include <QQmlApplicationEngine>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // Load bundled SIL OFL pixel arcade fonts from Qt resources.
    QFontDatabase::addApplicationFont(QStringLiteral(":/assets/fonts/PressStart2P-Regular.ttf"));
    QFontDatabase::addApplicationFont(QStringLiteral(":/assets/fonts/Silkscreen-Regular.ttf"));
    QFontDatabase::addApplicationFont(QStringLiteral(":/assets/fonts/Silkscreen-Bold.ttf"));

    FelgoApplication felgo;
    felgo.setPreservePlatformFonts(false);

    QQmlApplicationEngine qmlEngine;
    felgo.initialize(&qmlEngine);
    felgo.setLicenseKey(QStringLiteral(PRODUCT_LICENSE_KEY));
    felgo.setMainQmlFileName(QStringLiteral("qrc:/qml/Main.qml"));

    QObject::connect(
        &qmlEngine, &QQmlApplicationEngine::objectCreationFailed, &app,
        []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);

    qmlEngine.load(QUrl(felgo.mainQmlFileName()));
    if (qmlEngine.rootObjects().isEmpty()) {
        return -1;
    }

    return app.exec();
}
