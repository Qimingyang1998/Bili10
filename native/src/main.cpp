#include <bb/cascades/Application>
#include <bb/cascades/AbstractPane>
#include <bb/cascades/QmlDocument>
#include <QDebug>
#include "controller.h"
#include "account.h"
#include "webimage.h"
#include "asyncplayer.h"
#include <QtDeclarative/qdeclarative.h>

Q_DECL_EXPORT int main(int argc, char **argv)
{
    bb::cascades::Application app(argc, argv);
    Controller controller;
    WebImage::initialize(controller.coverWorker());
    qmlRegisterType<WebImage>("Bili10", 1, 0, "WebImage");
    qmlRegisterType<AsyncPlayer>("Bili10", 1, 0, "AsyncPlayer");
    Account account(controller.network());
    controller.setAccount(&account);
    bb::cascades::QmlDocument *qml = bb::cascades::QmlDocument::create("asset:///main.qml").parent(&app);
    qml->setContextProperty("bili", &controller);
    qml->setContextProperty("account", &account);
    bb::cascades::NavigationPane *root = qml->createRootObject<bb::cascades::NavigationPane>();
    if (!root) { qWarning() << qml->errors(); return 1; }
    controller.setNavigation(root);
    app.setScene(root);
    const int result=bb::cascades::Application::exec();
    WebImage::initialize(0);
    return result;
}
