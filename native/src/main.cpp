#include <bb/cascades/Application>
#include <bb/cascades/AbstractPane>
#include <bb/cascades/QmlDocument>
#include <QDebug>
#include <bb/device/DisplayInfo>
#include <bb/cascades/TabbedPane>
#include <bb/cascades/Tab>
#include "controller.h"
#include "account.h"
#include "webimage.h"
#include "asyncplayer.h"
#include <QtDeclarative/qdeclarative.h>

Q_DECL_EXPORT int main(int argc, char **argv)
{
    bb::cascades::Application app(argc, argv);
    const bool passport = bb::device::DisplayInfo().pixelSize() == QSize(1440, 1440);
    Controller controller(0, passport);
    WebImage::initialize(controller.coverWorker());
    qmlRegisterType<QTimer>("Bili10", 1, 0, "QTimer");
    qmlRegisterType<WebImage>("Bili10", 1, 0, "WebImage");
    qmlRegisterType<AsyncPlayer>("Bili10", 1, 0, "AsyncPlayer");
    Account account(controller.network());
    controller.setAccount(&account);
    const QString entry = passport ? "asset:///passport/main.qml" : "asset:///main.qml";
    bb::cascades::QmlDocument *qml = bb::cascades::QmlDocument::create(entry).parent(&app);
    qml->setContextProperty("bili", &controller);
    qml->setContextProperty("account", &account);
    bb::cascades::AbstractPane *root = qml->createRootObject<bb::cascades::AbstractPane>();
    if (!root) { qWarning() << qml->errors(); return 1; }
    bb::cascades::AbstractPane *content = root;
    if (passport) {
        bb::cascades::TabbedPane *tabs = qobject_cast<bb::cascades::TabbedPane *>(root);
        if (!tabs || !tabs->activeTab()) { qWarning() << "Missing Passport tab"; return 1; }
        content = tabs->activeTab()->content();
    }
    bb::cascades::NavigationPane *nav = qobject_cast<bb::cascades::NavigationPane *>(content);
    if (!nav) { qWarning() << "Missing Bili10 navigation"; return 1; }
    controller.setNavigation(nav);
    app.setScene(root);
    const int result=bb::cascades::Application::exec();
    WebImage::initialize(0);
    return result;
}
