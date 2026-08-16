#include "src/app.h"

#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("FlowDictate");
    app.setOrganizationName("FlowDictate");

    auto& flowApp = flowdictate::App::instance();

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("app", &flowApp);
    engine.load(QUrl(QStringLiteral("qrc:/FlowDictate/main.qml")));

    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    return app.exec();
}
