#include "src/app.h"

#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include <windows.h>

int WINAPI wWinMain(HINSTANCE /*hInstance*/, HINSTANCE /*hPrevInstance*/, PWSTR /*pCmdLine*/, int /*nCmdShow*/)
{
    int argc = 1;
    wchar_t* argv[] = {L"FlowDictate"};

    QApplication app(argc, argv);
    app.setApplicationName("FlowDictate");
    app.setOrganizationName("FlowDictate");
    app.setQuitOnLastWindowClosed(false);

    auto& flowApp = flowdictate::App::instance();
    if (!flowApp.initialize()) {
        return 1;
    }

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("app", &flowApp);
    engine.load(QUrl(QStringLiteral("qrc:/FlowDictate/main.qml")));

    const int result = app.exec();
    flowApp.shutdown();
    return result;
}

#ifndef _WIN32
int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("FlowDictate");
    app.setOrganizationName("FlowDictate");

    auto& flowApp = flowdictate::App::instance();
    if (!flowApp.initialize()) {
        return 1;
    }

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("app", &flowApp);
    engine.load(QUrl(QStringLiteral("qrc:/FlowDictate/main.qml")));

    const int result = app.exec();
    flowApp.shutdown();
    return result;
}
#endif
