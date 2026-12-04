#include <FelgoApplication>
#include <QApplication>
#include <QQmlApplicationEngine>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    FelgoApplication felgo;
    felgo.setPreservePlatformFonts(false);

    QQmlApplicationEngine qmlEngine;
    felgo.initialize(&qmlEngine);
    felgo.setLicenseKey(PRODUCT_LICENSE_KEY);
    felgo.setMainQmlFileName(QStringLiteral("qrc:/qml/Main.qml"));

    qmlEngine.load(QUrl(felgo.mainQmlFileName()));

    return app.exec();
}
