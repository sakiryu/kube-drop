#include "BlockImageProvider.h"

#include <FelgoApplication>
#include <QApplication>
#include <QCoreApplication>
#include <QFontDatabase>
#include <QIcon>
#include <QQmlApplicationEngine>

#ifdef USE_FELGO_HOT_RELOAD
#include <FelgoHotReload>
#endif

using namespace Qt::StringLiterals;

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setWindowIcon(QIcon(u":/assets/icons/app_icon.png"_s));

    // Load bundled SIL OFL pixel arcade fonts from Qt resources.
    QFontDatabase::addApplicationFont(u":/assets/fonts/PressStart2P-Regular.ttf"_s);
    QFontDatabase::addApplicationFont(u":/assets/fonts/Silkscreen-Regular.ttf"_s);
    QFontDatabase::addApplicationFont(u":/assets/fonts/Silkscreen-Bold.ttf"_s);

    FelgoApplication felgo;
    felgo.setPreservePlatformFonts(false);

    QQmlApplicationEngine qmlEngine;
    felgo.initialize(&qmlEngine);
    felgo.setLicenseKey(QStringLiteral(PRODUCT_LICENSE_KEY));

    // Register procedural block sprite provider for single-node BlockCell rendering.
    qmlEngine.addImageProvider(u"blocks"_s, new KubeDrop::BlockImageProvider);

#ifdef USE_FELGO_HOT_RELOAD
    // Connect to Felgo Live Server for live QML reloads alongside the C++ engine.
    FelgoHotReload felgoHotReload(&qmlEngine);
#else
    felgo.setMainQmlFileName(u"qrc:/qml/Main.qml"_s);

    QObject::connect(
        &qmlEngine, &QQmlApplicationEngine::objectCreationFailed, &app,
        []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);

    qmlEngine.load(QUrl(felgo.mainQmlFileName()));
    if (qmlEngine.rootObjects().isEmpty()) {
        return -1;
    }
#endif

    return app.exec();
}
