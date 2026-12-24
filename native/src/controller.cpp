#include "controller.h"
#include "biliapi.h"
#include "cookiejar.h"
#include <bb/cascades/QmlDocument>
#include <bb/cascades/Page>
#include <bb/cascades/KeyListener>
#include <bb/cascades/Application>
#include <QtDeclarative/QDeclarativeError>
#include <QtDeclarative/QDeclarativeEngine>
#include <bb/data/JsonDataAccess>
#include <QtNetwork/QNetworkRequest>
#include <QtNetwork/QSslCertificate>
#include <QtNetwork/QSslConfiguration>
#include <QtNetwork/QSslSocket>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QRegExp>

static const qint64 MaxVideoBytes = 256LL * 1024 * 1024;
static const char UserAgent[] = "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36";

Controller::Controller(QObject *parent, bool passport)
    : QObject(parent), m_passport(passport), m_network(this), m_discussion(&m_network), m_model(this), m_seekRepeater(this), m_streamWorker(0), m_coverWorker(0),
      m_streamSerial(0), m_waitingStream(false), m_downloadFirst(false), m_hasMore(false), m_feedIndex(0),
      m_recommendFreshIndex(0), m_recommendReloadPending(false),
      m_reply(0), m_settings("Bili10", "Bili10"),
      m_file(0), m_operation(None), m_pending(None), m_account(0), m_keyTime(0), m_downloaded(0),
      m_part(0), m_quality(16), m_page(1), m_loadedPage(0), m_progress(-1), m_redirects(0),
      m_append(false), m_updatingModel(false), m_autoPlayPending(false), m_tlsReady(false), m_listOperation(None)
{
    m_status = QString::fromUtf8("手机直连 B 站");
    m_recent = m_settings.value("history").toList();
    connect(this, SIGNAL(videoReady()), this, SLOT(openVideoPage()));
    connect(&m_seekRepeater, SIGNAL(step(int)), this, SIGNAL(seekStep(int)));
    if (bb::cascades::Application::instance()) {
        connect(bb::cascades::Application::instance(), SIGNAL(thumbnail()), &m_seekRepeater, SLOT(stop()));
        connect(bb::cascades::Application::instance(), SIGNAL(invisible()), &m_seekRepeater, SLOT(stop()));
        connect(bb::cascades::Application::instance(), SIGNAL(asleep()), &m_seekRepeater, SLOT(stop()));
    }
    QDir().mkpath("data");
    m_network.setCookieJar(new CookieJar(&m_network));
    m_timeout.setSingleShot(true);
    connect(&m_timeout, SIGNAL(timeout()), this, SLOT(timedOut()));
    QFile ca("app/native/assets/cacert.pem");
    if (ca.open(QIODevice::ReadOnly)) {
        QSslConfiguration ssl = QSslConfiguration::defaultConfiguration();
        // Negotiate with the system OpenSSL instead of pinning Qt 4's TLS 1.0 method.
        ssl.setProtocol(QSsl::TlsV1SslV3);
        const QList<QSslCertificate> certificates = QSslCertificate::fromData(ca.readAll());
        m_tlsReady = !certificates.isEmpty();
        ssl.setCaCertificates(certificates);
        ssl.setPeerVerifyMode(QSslSocket::VerifyPeer);
        QSslConfiguration::setDefaultConfiguration(ssl);
    }
    QDir().mkpath("data/video-cache");
    const QFileInfoList partials = QDir("data/video-cache").entryInfoList(QStringList() << "partial-*", QDir::Files);
    for (int i = 0; i < partials.size(); ++i) QFile::remove(partials.at(i).absoluteFilePath());
    trimCache();
    qRegisterMetaType<QUrl>("QUrl");qRegisterMetaType<qint64>("qint64");
    m_streamWorker=new MediaSource(QFileInfo("data/stream-cache").absoluteFilePath());
    m_streamWorker->moveToThread(&m_streamThread);
    connect(this,SIGNAL(configureStream(QUrl,qint64,QString,uint)),m_streamWorker,SLOT(configure(QUrl,qint64,QString,uint)),Qt::QueuedConnection);
    connect(this,SIGNAL(stopStream()),m_streamWorker,SLOT(stop()),Qt::QueuedConnection);
    connect(m_streamWorker,SIGNAL(ready(QString,uint)),this,SLOT(streamReady(QString,uint)),Qt::QueuedConnection);
    connect(m_streamWorker,SIGNAL(failed(QString,uint)),this,SLOT(streamFailed(QString,uint)),Qt::QueuedConnection);
    connect(&m_streamThread,SIGNAL(finished()),m_streamWorker,SLOT(deleteLater()));m_streamThread.start();
    m_coverWorker=new CoverWorker(QFileInfo("data/covers").absoluteFilePath());m_coverWorker->moveToThread(&m_coverThread);
    connect(this,SIGNAL(pauseCovers(bool)),m_coverWorker,SLOT(setPaused(bool)),Qt::QueuedConnection);
    connect(this,SIGNAL(discardCovers()),m_coverWorker,SLOT(discardQueue()),Qt::QueuedConnection);
    connect(&m_coverThread,SIGNAL(finished()),m_coverWorker,SLOT(deleteLater()));m_coverThread.start();
}
Controller::~Controller() {
    abortRequest();resetDownload();
    if(m_streamThread.isRunning())QMetaObject::invokeMethod(m_streamWorker,"stop",Qt::BlockingQueuedConnection);
    m_streamThread.quit();m_coverThread.quit();m_streamThread.wait();m_coverThread.wait();
}
void Controller::stopMedia(){stopSeekHold();++m_streamSerial;m_waitingStream=false;emit stopStream();emit changed();}
void Controller::streamReady(const QString &url,uint serial){
    if(serial!=m_streamSerial || !m_waitingStream)return;
    m_waitingStream=false;m_media=url;m_status=QString::fromUtf8("正在缓冲，可拖动进度条");emit changed();emit mediaReady();
}
void Controller::streamFailed(const QString &error,uint serial){
    if(serial!=m_streamSerial)return;m_waitingStream=false;emit pauseCovers(false);reportUiError(error);
}
void Controller::publish(const QVariantList &items,bool append,bool more){
    m_updatingModel=true;
    if(!append){m_videos.clear();m_model.clear();}
    QVariantList added=BiliApi::uniquePage(m_videos,items);
    while(m_videos.size()+added.size()>400)added.removeLast();
    m_videos+=added;if(!added.isEmpty())m_model.append(added);
    m_hasMore=more && !added.isEmpty() && m_videos.size()<400;m_updatingModel=false;emit listChanged();
}
void Controller::selectFeed(int index){
    if(index<0 || index>5)return;if(busy())cancel();
    m_feedIndex=index;m_hasMore=false;emit discardCovers();
    if(index==0)recommendations(false);else if(index==1)cloudHistory(false);else if(index==2)favorites(false);else if(index==3)dynamics(false);else if(index==4)history();else popular(false);
    emit changed();
}
void Controller::more(){
    if(busy() || m_updatingModel || !m_hasMore)return;
    if(m_listOperation==Popular)popular(true);else if(m_listOperation==Search)search(m_keyword,true);
    else if(m_listOperation==Recommendations)recommendations(true);
    else if(m_listOperation==Dynamics)dynamics(true);else if(m_listOperation==FavoriteItems)favorites(true);else if(m_listOperation==CloudHistory)cloudHistory(true);
}
void Controller::accountFeed(int index)
{
    if (index < 1 || index > 4 || !m_navigation || m_navigation->top() != m_accountPage.data()) return;
    m_navigation->pop();
    selectFeed(index);
}
void Controller::showHistory(){if(m_navigation && m_navigation->top()==m_accountPage.data())m_navigation->pop();selectFeed(1);}
void Controller::showRecent(){if(m_navigation && m_navigation->top()==m_accountPage.data())m_navigation->pop();selectFeed(4);}
void Controller::cloudHistory(bool more){
    if(busy())return;
    if(!m_account || !m_account->property("loggedIn").toBool()){m_hasMore=false;reportUiError(QString::fromUtf8("请先登录，再查看B站观看历史"));return;}
    m_append=more && m_listOperation==CloudHistory;
    if(!m_append){m_historyMax.clear();m_historyTime.clear();}
    begin(CloudHistory);
}
void Controller::reportUiError(const QString &message) { m_status = message.left(2000); emit changed(); }
void Controller::setAccount(QObject *account)
{
    if (m_account) disconnect(m_account, SIGNAL(changed()), this, SLOT(accountChanged()));
    m_account = account;
    if (m_account) connect(m_account, SIGNAL(changed()), this, SLOT(accountChanged()));
    accountChanged();
}
void Controller::accountChanged()
{
    const QString mid = m_account && m_account->property("loggedIn").toBool() ? m_account->property("mid").toString() : QString();
    if (mid == m_lastAccountMid) return;
    m_lastAccountMid = mid; m_recommendFreshIndex = 0; m_recommendShown.clear();
    if (busy() && m_pending == Recommendations) cancel();
    if (m_listOperation == Recommendations) {
        publish(QVariantList(), false, false);
        m_status = mid.isEmpty() ? QString::fromUtf8("请先登录，再查看我的推荐") : QString::fromUtf8("账号已更新，正在准备我的推荐");
    }
    m_recommendReloadPending = m_feedIndex == 0 && m_listOperation != Search && !mid.isEmpty();
    if (m_recommendReloadPending && !busy() && (!m_navigation || m_navigation->top() != m_videoPage.data())) recommendations(false);
    emit changed();
}
bb::cascades::Page *Controller::createPage(const QString &file)
{
    if (file != "VideoPage.qml" && file != "AccountPage.qml") return 0;
    bb::cascades::QmlDocument *document = bb::cascades::QmlDocument::create((m_passport ? "asset:///passport/" : "asset:///") + file).parent(this);
    document->setContextProperty("bili", this);
    document->setContextProperty("discussion", &m_discussion);
    if (m_account) document->setContextProperty("account", m_account);
    bb::cascades::Page *page = document->createRootObject<bb::cascades::Page>();
    if (!page) {
        QString error = QString::fromUtf8("页面创建失败：") + file;
        for (int i=0;i<document->errors().size();++i) error += "\n" + document->errors().at(i).toString();
        reportUiError(error); document->deleteLater();
    } else {
        QDeclarativeEngine::setObjectOwnership(page, QDeclarativeEngine::CppOwnership);
        if (file == "VideoPage.qml") {
            bb::cascades::KeyListener *keys = new bb::cascades::KeyListener(page);
            connect(keys, SIGNAL(keyEvent(bb::cascades::KeyEvent*)), this, SLOT(videoKeyEvent(bb::cascades::KeyEvent*)));
            connect(keys, SIGNAL(keyLongReleased(bb::cascades::KeyEvent*)), this, SLOT(videoKeyEvent(bb::cascades::KeyEvent*)));
            page->addKeyListener(keys);
        }
    }
    return page;
}
void Controller::setNavigation(bb::cascades::NavigationPane *navigation)
{
    m_navigation = navigation;
    connect(navigation, SIGNAL(popTransitionEnded(bb::cascades::Page*)), this, SLOT(pagePopped(bb::cascades::Page*)));
    connect(navigation, SIGNAL(pushTransitionEnded(bb::cascades::Page*)), this, SLOT(pagePushed(bb::cascades::Page*)));
}
void Controller::openVideoPage()
{
    if (!m_navigation) { reportUiError(QString::fromUtf8("原生导航尚未就绪")); return; }
    if (!m_videoPage) m_videoPage = createPage("VideoPage.qml");
    if (!m_videoPage) return;
    if (!QMetaObject::invokeMethod(m_videoPage.data(), "refreshParts", Qt::DirectConnection)) {
        reportUiError(QString::fromUtf8("视频页初始化失败，无法调用refreshParts")); return;
    }
    emit pauseCovers(true);m_autoPlayPending=true;
    if (m_navigation->top() != m_videoPage.data()) m_navigation->push(m_videoPage.data());
    else pagePushed(m_videoPage.data());
}
void Controller::openAccount()
{
    stopSeekHold();
    if(busy() && m_pending==Details)cancel();
    if (!m_navigation) { reportUiError(QString::fromUtf8("原生导航尚未就绪")); return; }
    if (!m_accountPage) m_accountPage = createPage("AccountPage.qml");
    if (m_accountPage && m_navigation->top() != m_accountPage.data()) m_navigation->push(m_accountPage.data());
}
void Controller::back()
{
    if (m_navigation && (m_navigation->top() == m_videoPage.data() ||
                         m_navigation->top() == m_accountPage.data()))
        m_navigation->pop();
}
void Controller::refreshList()
{
    if (busy()) return;
    if (m_listOperation == Search) search(m_keyword, false);
    else selectFeed(m_feedIndex);
}
void Controller::pagePopped(bb::cascades::Page *page)
{
    stopSeekHold();
    if(page==m_videoPage.data()){ m_discussion.clearVideo(); emit pauseCovers(false); }
    if (page) QMetaObject::invokeMethod(page, "stopPlayback", Qt::DirectConnection);
    emit homeVisible();
    if (m_recommendReloadPending && m_feedIndex == 0 && !busy()) recommendations(false);
}
void Controller::pagePushed(bb::cascades::Page *page)
{
    if (m_passport && page == m_accountPage.data() && m_account) QMetaObject::invokeMethod(m_account, "enterPage");
    if(page==m_videoPage.data() && m_autoPlayPending){m_autoPlayPending=false;QMetaObject::invokeMethod(page,"playSelection",Qt::DirectConnection);}
}
void Controller::videoKeyEvent(bb::cascades::KeyEvent *event)
{
    if (!event || !m_navigation || m_navigation->top() != m_videoPage.data()) { stopSeekHold(); return; }
    const QChar cap = QChar(ushort(event->keycap())).toLower();
    const QChar key = QChar(ushort(event->key())).toLower();
    const int direction = (cap == QChar('a') || key == QChar('a')) ? -1 :
        ((cap == QChar('d') || key == QChar('d')) ? 1 : 0);
    if (!direction) return;
    if (event->isPressed()) {
        if (event->isAltPressed() || event->isCtrlPressed()) return;
        m_seekRepeater.press(direction);
    } else m_seekRepeater.release(direction);
    event->accept();
}

QStringList Controller::partTitles() const
{
    QStringList titles;
    for (int i = 0; i < m_parts.size(); ++i)
        titles << QString("P%1 ").arg(i + 1) + m_parts.at(i).toMap().value("part").toString();
    return titles;
}
void Controller::abortRequest()
{
    m_timeout.stop();
    if (m_reply) {
        disconnect(m_reply, 0, this, 0);
        m_reply->abort(); m_reply->deleteLater(); m_reply = 0;
    }
}
void Controller::resetDownload()
{
    if (m_file) { delete m_file; m_file = 0; }
    m_progress = -1; m_downloaded = 0;
}
void Controller::cancel()
{
    stopMedia();
    abortRequest(); resetDownload(); m_operation = None; m_pending = None;
    m_status = QString::fromUtf8("已取消"); emit changed();
}
void Controller::fail(const QString &message)
{
    stopMedia();
    abortRequest(); resetDownload(); m_operation = None; m_pending = None;
    m_status = message; emit changed();
}
void Controller::begin(Operation op)
{
    abortRequest(); resetDownload(); m_pending = op;
    if (!QSslSocket::supportsSsl()) { fail(QString::fromUtf8("系统 HTTPS 组件不可用")); return; }
    if (!m_tlsReady) { fail(QString::fromUtf8("应用 HTTPS 证书资源加载失败")); return; }
    const qint64 now = QDateTime::currentDateTime().toTime_t();
    if ((op == Search || op == PlayUrl || op == Recommendations) && (m_key.isEmpty() || now - m_keyTime > 3600 || now < m_keyTime))
        send(QUrl("https://api.bilibili.com/x/web-interface/nav"), Nav);
    else sendApi();
}
void Controller::popular(bool more)
{
    if (busy()) return;
    m_append = more && m_listOperation == Popular;
    m_page = m_append ? m_loadedPage + 1 : 1; begin(Popular);
}
void Controller::recommendations(bool more)
{
    if (busy()) return;
    m_recommendReloadPending = false;
    const QString mid = m_account && m_account->property("loggedIn").toBool() ? m_account->property("mid").toString() : QString();
    if (mid.isEmpty()) {
        m_listOperation = Recommendations; m_listTitle = QString::fromUtf8("我的推荐");
        publish(QVariantList(), false, false);
        reportUiError(QString::fromUtf8("请先在“我的”中扫码登录；公开热门可从浏览列表单独进入")); return;
    }
    m_recommendAccount = mid;
    m_append = more && m_listOperation == Recommendations;
    m_page = m_recommendFreshIndex + 1;
    if (!m_append) {
        m_listOperation = Recommendations; m_listTitle = QString::fromUtf8("我的推荐");
        publish(QVariantList(), false, false);
    }
    begin(Recommendations);
}
void Controller::search(const QString &text, bool more)
{
    if (busy()) return;
    const QString query = text.trimmed();
    if (!BiliApi::extractBvid(query).isEmpty()) { load(query); return; }
    if (query.isEmpty() || query.size() > 100) { fail(QString::fromUtf8("请输入 1 至 100 字的搜索词或 BV 号")); return; }
    m_append = more && m_listOperation == Search && m_keyword == query;
    m_page = m_append ? m_loadedPage + 1 : 1; m_keyword = query; begin(Search);
}
void Controller::history()
{
    if (busy()) return;
    m_listOperation = None; m_loadedPage = 0;
    m_listTitle = QString::fromUtf8("最近打开");
    publish(m_recent,false,false);
    m_status = m_videos.isEmpty() ? QString::fromUtf8("还没有本机记录") : QString::fromUtf8("点选视频继续观看");
    emit changed();
}
void Controller::dynamics(bool more)
{
    if (busy()) return;
    if (!m_account || !m_account->property("loggedIn").toBool()) { reportUiError(QString::fromUtf8("请先在“我的”中扫码登录，再查看关注动态")); return; }
    m_append = more && m_listOperation == Dynamics;
    if (!m_append) m_offset.clear();
    begin(Dynamics);
}
void Controller::favorites(bool more)
{
    if (busy()) return;
    if (!m_account || !m_account->property("loggedIn").toBool()) { reportUiError(QString::fromUtf8("请先在“我的”中扫码登录，再查看收藏")); return; }
    m_append = more && m_listOperation == FavoriteItems;
    m_page = m_append ? m_loadedPage + 1 : 1;
    begin(m_append && !m_favoriteId.isEmpty() ? FavoriteItems : FavoriteFolders);
}
void Controller::load(const QString &text)
{
    if (busy()) return;
    const QString bvid = BiliApi::extractBvid(text.trimmed());
    if (bvid.isEmpty()) { fail(QString::fromUtf8("请输入完整 BV 号或含 BV 号的视频链接")); return; }
    m_bvid = bvid; m_parts.clear(); m_media.clear(); begin(Details);
}
void Controller::playPart(int index, int quality, bool downloadFirst)
{
    if (busy() || index < 0 || index >= m_parts.size()) return;
    if (!m_passport && quality != 16 && quality != 32) return;
    if (quality <= 0 || quality > 255) return;
    stopMedia();m_downloadFirst=downloadFirst;m_part = index; m_quality = quality; m_media.clear();
    const QString cid = m_parts.at(index).toMap().value("cid").toString();
    if (!QRegExp("[1-9][0-9]{0,18}").exactMatch(cid) || cid.toLongLong()<=0) { fail(QString::fromUtf8("视频分P标识无效")); return; }
    m_discussion.setPart(cid);
    m_cachePath = QFileInfo(QString("data/video-cache/%1-%2-%3.mp4").arg(m_bvid, cid).arg(quality)).absoluteFilePath();
    if (QFileInfo(m_cachePath).size() > 0) {
        m_media = QUrl::fromLocalFile(m_cachePath).toString();
        m_status = QString::fromUtf8("播放手机缓存"); emit changed(); emit mediaReady(); return;
    }
    begin(PlayUrl);
}
void Controller::sendApi()
{
    QUrl url("https://api.bilibili.com"); QMap<QString, QString> args;
    if (m_pending == Popular) {
        url.setPath("/x/web-interface/popular"); url.addQueryItem("ps", "12"); url.addQueryItem("pn", QString::number(m_page));
    } else if (m_pending == Recommendations) {
        url.setPath("/x/web-interface/wbi/index/top/feed/rcmd");
        args = BiliApi::recommendationParameters(m_page, m_recommendShown);
    } else if (m_pending == Details) {
        url.setPath("/x/web-interface/view"); url.addQueryItem("bvid", m_bvid);
    } else if (m_pending == Search) {
        url.setPath("/x/web-interface/wbi/search/type");
        args["search_type"] = "video"; args["keyword"] = m_keyword; args["page"] = QString::number(m_page);
    } else if (m_pending == PlayUrl) {
        url.setPath("/x/player/wbi/playurl");
        args["bvid"] = m_bvid; args["cid"] = m_parts.at(m_part).toMap().value("cid").toString();
        args["qn"] = QString::number(m_quality); args["fnval"] = "1"; args["fnver"] = "0";
        args["platform"] = "html5"; args["high_quality"] = m_quality >= 64 ? "1" : "0"; if (m_passport) args["fourk"] = "1";
    } else if (m_pending == Dynamics) {
        url.setPath("/x/polymer/web-dynamic/v1/feed/all");url.addQueryItem("type","video");
        if (!m_offset.isEmpty())url.addQueryItem("offset",m_offset);
    } else if (m_pending == FavoriteFolders) {
        url.setPath("/x/v3/fav/folder/created/list-all");url.addQueryItem("up_mid",m_account->property("mid").toString());
    } else if (m_pending == FavoriteItems) {
        url.setPath("/x/v3/fav/resource/list");url.addQueryItem("media_id",m_favoriteId);
        url.addQueryItem("pn",QString::number(m_page));url.addQueryItem("ps","12");
    } else if(m_pending==CloudHistory){
        url.setPath("/x/web-interface/history/cursor");url.addQueryItem("type","archive");url.addQueryItem("ps","20");
        if(!m_historyMax.isEmpty()){url.addQueryItem("max",m_historyMax);url.addQueryItem("view_at",m_historyTime);url.addQueryItem("business","archive");}
    } else { fail(QString::fromUtf8("请求状态无效")); return; }
    if (!args.isEmpty()) url.setEncodedQuery(BiliApi::signedQuery(args, m_key, QDateTime::currentDateTime().toTime_t()));
    send(url, m_pending);
}
void Controller::send(const QUrl &url, Operation op, int redirects)
{
    abortRequest();
    m_operation = op; m_requestUrl = url; m_redirects = redirects; m_body.clear(); m_tlsDetail.clear();
    QNetworkRequest req(url);
    req.setRawHeader("User-Agent", UserAgent); req.setRawHeader("Referer", "https://www.bilibili.com/");
    req.setRawHeader("Accept-Encoding", "identity"); req.setRawHeader("Accept", op == Download ? "*/*" : "application/json");
    m_reply = m_network.get(req); m_reply->setReadBufferSize(256 * 1024);
    connect(m_reply, SIGNAL(finished()), this, SLOT(finished()));
    connect(m_reply, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(tlsErrors(QList<QSslError>)));
    connect(m_reply, SIGNAL(readyRead()), this, SLOT(downloadData()));
    if (op == Download) {
        connect(m_reply, SIGNAL(downloadProgress(qint64,qint64)), this, SLOT(downloadProgressed(qint64,qint64)));
        m_status = QString::fromUtf8("正在直连下载视频到手机，完成后自动播放…");
    } else m_status = QString::fromUtf8("正在直连 B 站…");
    m_timeout.start(30000); emit changed();
}
void Controller::timedOut() { fail(QString::fromUtf8("连接超时，请检查手机网络后重试")); }
void Controller::tlsErrors(const QList<QSslError> &errors)
{
    QStringList messages;
    for (int i = 0; i < errors.size() && i < 3; ++i) messages << errors.at(i).errorString();
    m_tlsDetail = messages.join("; ").left(800);
}
void Controller::download(const QUrl &url)
{
    m_file = new QTemporaryFile("data/video-cache/partial-XXXXXX");
    if (!m_file->open()) { fail(QString::fromUtf8("无法创建视频缓存，请检查手机存储空间")); return; }
    m_downloaded = 0; m_progress = 0; send(url, Download);
}
void Controller::downloadData()
{
    if (!m_reply) return;
    const QByteArray bytes = m_reply->readAll();
    if (m_operation != Download) {
        if (m_body.size() + bytes.size() > 4 * 1024 * 1024) { fail(QString::fromUtf8("接口响应过大")); return; }
        m_body += bytes; return;
    }
    if (!m_file || m_reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 200) return;
    const qint64 expected = m_reply->header(QNetworkRequest::ContentLengthHeader).toLongLong();
    if (expected > MaxVideoBytes || m_downloaded + bytes.size() > MaxVideoBytes) {
        fail(QString::fromUtf8("此视频超过 256 MB 缓存上限，请选择较低清晰度或其他分P")); return;
    }
    if (m_file->write(bytes) != bytes.size()) { fail(QString::fromUtf8("写入视频失败，请检查手机剩余空间")); return; }
    m_downloaded += bytes.size();
    if (!bytes.isEmpty()) m_timeout.start(30000);
}
void Controller::downloadProgressed(qint64 received, qint64 total)
{
    const int progress = total > 0 ? qMin(99, int(received * 100 / total)) : 0;
    if (progress != m_progress) { m_progress = progress; emit changed(); }
}
void Controller::finished()
{
    if (!m_reply) return;
    QNetworkReply *reply = m_reply;
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QVariant redirect = reply->attribute(QNetworkRequest::RedirectionTargetAttribute);
    if (redirect.isValid() && status >= 300 && status < 400) {
        const QUrl next = m_requestUrl.resolved(redirect.toUrl());
        const bool allowed = m_operation == Download ? BiliApi::mediaUrlAllowed(next) :
            next.scheme() == "https" && next.host() == "api.bilibili.com" && next.userInfo().isEmpty() && next.port(443) == 443;
        if (!allowed || m_redirects >= 4) { fail(QString::fromUtf8("服务器返回了不支持的重定向")); return; }
        send(next, m_operation, m_redirects + 1); return;
    }
    if (reply->error() != QNetworkReply::NoError || status != 200) {
        QString message;
        if (reply->error() == QNetworkReply::SslHandshakeFailedError)
            message = QString::fromUtf8("HTTPS 握手失败，请检查手机日期和系统网络兼容性：") +
                (m_tlsDetail.isEmpty() ? reply->errorString() : m_tlsDetail);
        else message = QString::fromUtf8("连接失败（HTTP %1）：").arg(status) + reply->errorString();
        fail(message); return;
    }
    downloadData();
    if (!m_reply) return;
    if (m_operation == Download) {
        if (!m_file) return;
        const qint64 expected = reply->header(QNetworkRequest::ContentLengthHeader).toLongLong();
        if (m_downloaded < 12 || (expected > 0 && m_downloaded != expected)) { fail(QString::fromUtf8("视频下载不完整，请重试")); return; }
        if (!m_file->flush() || !m_file->seek(4) || m_file->read(4) != "ftyp") { fail(QString::fromUtf8("服务器没有返回完整 MP4 文件")); return; }
        m_file->close();
        if (QFile::exists(m_cachePath) || !m_file->rename(m_cachePath)) { fail(QString::fromUtf8("无法保存完整视频缓存")); return; }
        m_file->setAutoRemove(false); delete m_file; m_file = 0;
        abortRequest(); m_progress = -1; m_operation = None;
        m_media = QUrl::fromLocalFile(m_cachePath).toString(); trimCache();
        m_status = QString::fromUtf8("视频已缓存到手机，可以播放"); emit changed(); emit mediaReady(); return;
    }
    const QByteArray body = m_body; const Operation completed = m_operation; abortRequest();
    bb::data::JsonDataAccess json;
    const QVariantMap envelope = json.loadFromBuffer(BiliApi::preserveContentIds(body)).toMap();
    if (json.hasError() || !envelope.contains("code")) { fail(QString::fromUtf8("B 站返回了无法识别的数据")); return; }
    const int code = envelope.value("code").toInt(); const QVariantMap data = envelope.value("data").toMap();
    if (completed == Nav) {
        if (m_pending == Recommendations && (code != 0 || !data.value("isLogin").toBool() ||
            QString::number(data.value("mid").toLongLong()) != m_recommendAccount)) {
            fail(QString::fromUtf8("登录状态已失效，请在“我的”中重新检查或扫码登录"));
            if (m_account) QMetaObject::invokeMethod(m_account, "refresh", Qt::QueuedConnection);
            return;
        }
        const QVariantMap keys = data.value("wbi_img").toMap();
        const QString image = QFileInfo(QUrl(keys.value("img_url").toString()).path()).baseName();
        const QString sub = QFileInfo(QUrl(keys.value("sub_url").toString()).path()).baseName();
        m_key = BiliApi::mixinKey(image, sub);
        m_discussion.setKey(m_key);
        if (m_key.isEmpty()) { fail(QString::fromUtf8("无法获取 B 站签名参数，请稍后重试")); return; }
        m_keyTime = QDateTime::currentDateTime().toTime_t(); sendApi(); return;
    }
    if (code != 0 || data.contains("v_voucher")) {
        if (code == -403 || code == -352) m_key.clear();
        fail(QString::fromUtf8("B 站接口 %1：").arg(code) + envelope.value("message").toString() +
             (data.contains("v_voucher") ? QString::fromUtf8("，当前请求需要平台校验") : QString())); return;
    }
    m_operation = None;
    if (completed == Recommendations) {
        if (!m_account || !m_account->property("loggedIn").toBool() ||
            m_account->property("mid").toString() != m_recommendAccount ||
            !BiliApi::recommendationMatchesAccount(data, m_recommendAccount)) {
            publish(QVariantList(), false, false);
            fail(QString::fromUtf8("推荐接口未确认当前账号，请在“我的”中检查登录后重试")); return;
        }
        if (!data.value("item").canConvert<QVariantList>()) {
            fail(QString::fromUtf8("推荐接口返回了无法识别的视频列表")); return;
        }
        const QVariantList items = BiliApi::recommendationItems(data);
        m_recommendFreshIndex = m_page;
        m_listOperation = Recommendations; m_listTitle = QString::fromUtf8("我的推荐");
        publish(items, m_append, !data.value("item").toList().isEmpty());
        m_recommendShown = BiliApi::recommendationShowlist(m_videos);
        m_status = items.isEmpty() ? QString::fromUtf8("这一批没有可播放的视频，请点换一批") : QString::fromUtf8("已按当前登录账号加载推荐");
        emit changed(); return;
    }
    if(completed==CloudHistory){
        const QVariantList rows=data.value("list").toList();QVariantList items;
        for(int i=0;i<rows.size();++i){QVariantMap raw=rows.at(i).toMap();const QVariantMap entry=raw.value("history").toMap();
            if(entry.value("business").toString()!="archive")continue;
            raw["bvid"]=entry.value("bvid");raw["pic"]=raw.value("cover");raw["author"]=raw.value("author_name");
            items<<BiliApi::videoItem(raw);
        }
        const QVariantMap cursor=data.value("cursor").toMap();const QString next=cursor.value("max").toString(),at=cursor.value("view_at").toString();
        const bool more=!rows.isEmpty() && next.toLongLong()>0 && at.toLongLong()>0 && (next!=m_historyMax || at!=m_historyTime);
        m_historyMax=next;m_historyTime=at;m_listOperation=CloudHistory;m_listTitle=QString::fromUtf8("B站观看历史");
        publish(items,m_append,more);m_status=items.isEmpty()?QString::fromUtf8("没有更多观看历史"):QString::fromUtf8("已加载B站观看历史");emit changed();return;
    }
    if (completed == FavoriteFolders) {
        const QVariantList folders = data.value("list").toList();
        if (folders.isEmpty()) { m_listTitle=QString::fromUtf8("收藏");publish(QVariantList(),false,false);m_status=QString::fromUtf8("没有收藏夹");emit changed();return; }
        m_favoriteId=QString::number(folders.first().toMap().value("id").toLongLong());
        m_favoriteTitle=folders.first().toMap().value("title").toString();m_pending=FavoriteItems;sendApi();return;
    }
    if (completed == Dynamics || completed == FavoriteItems) {
        const QVariantList rows=data.value(completed==Dynamics ? "items" : "medias").toList();
        QVariantList items;
        for (int i=0;i<rows.size();++i) {
            QVariantMap raw=rows.at(i).toMap();
            if (completed==Dynamics) {
                const QVariantMap modules=raw.value("modules").toMap();
                raw=modules.value("module_dynamic").toMap().value("major").toMap().value("archive").toMap();
                raw["pic"]=raw.value("cover");raw["duration"]=raw.value("duration_text");
                raw["play"]=raw.value("stat").toMap().value("play");raw.remove("stat");
                raw["author"]=modules.value("module_author").toMap().value("name");
            } else {
                if (raw.value("bvid").toString().isEmpty())raw["bvid"]=raw.value("bv_id");
                raw["pic"]=raw.value("cover");raw["author"]=raw.value("upper").toMap().value("name");
                raw["play"]=raw.value("cnt_info").toMap().value("play");
            }
            const QVariantMap item=BiliApi::videoItem(raw);
            if (!BiliApi::extractBvid(item.value("bvid").toString()).isEmpty())items<<item;
        }
        const bool more=completed==Dynamics ? (!data.value("offset").toString().isEmpty() && data.value("offset").toString()!=m_offset && data.value("has_more").toBool()) : data.value("has_more").toBool();
        m_offset=data.value("offset").toString();m_listOperation=completed;m_loadedPage=m_page;
        m_listTitle=completed==Dynamics ? QString::fromUtf8("关注动态") : QString::fromUtf8("收藏：")+m_favoriteTitle;
        m_status=rows.isEmpty()?QString::fromUtf8("没有更多视频"):QString::fromUtf8("点选封面观看");
        publish(items,m_append,more);emit changed();return;
    }
    if (completed == Popular || completed == Search) {
        const QVariantList rows = data.value(completed == Popular ? "list" : "result").toList();
        QVariantList items;
        for (int i = 0; i < rows.size(); ++i) {
            const QVariantMap item = BiliApi::videoItem(rows.at(i).toMap());
            if (!BiliApi::extractBvid(item.value("bvid").toString()).isEmpty())items<<item;
        }
        m_listOperation = completed; m_loadedPage = m_page;
        m_listTitle = completed == Popular ? QString::fromUtf8("热门视频") : QString::fromUtf8("搜索：") + m_keyword;
        const bool more=completed==Popular ? !data.value("no_more").toBool() : m_page<data.value("numPages").toInt();
        publish(items,m_append,more);
        m_status = rows.isEmpty() ? QString::fromUtf8("没有更多视频") : QString::fromUtf8("已加载 %1 条").arg(m_videos.size());
    } else if (completed == Details) {
        if (data.value("bvid").toString() != m_bvid) { fail(QString::fromUtf8("未取得视频详情")); return; }
        m_title = BiliApi::plainText(data.value("title").toString());
        m_discussion.setVideo(data.value("aid").toString());
        m_author = data.value("owner").toMap().value("name").toString();
        m_cover = data.value("pic").toString();
        m_description = BiliApi::plainText(data.value("desc").toString()); m_parts = data.value("pages").toList();
        remember(BiliApi::videoItem(data));
        m_status = m_parts.isEmpty() ? QString::fromUtf8("没有可播放的分P") : QString::fromUtf8("选择分P后播放");
        emit changed(); emit videoReady(); return;
    } else if (completed == PlayUrl) {
        const QVariantList streams = data.value("durl").toList();
        if (streams.size() != 1 || !data.value("format").toString().startsWith("mp4")) {
            fail(QString::fromUtf8("此视频没有单段 H.264 MP4，当前版本暂不支持 DASH 音视频合并")); return;
        }
        const QVariantMap stream = streams.first().toMap();
        QUrl media = BiliApi::secureMediaUrl(stream.value("url").toString());
        const QVariantList backups = stream.value("backup_url").toList();
        for (int i = 0; media.isEmpty() && i < backups.size(); ++i) media = BiliApi::secureMediaUrl(backups.at(i).toString());
        if (media.isEmpty()) { fail(QString::fromUtf8("没有可用的 HTTPS 视频地址")); return; }
        const int actual = data.value("quality").toInt();
        if (m_passport && actual <= 0) { fail(QString::fromUtf8("无法确认实际画质")); return; }
        if (m_passport) {
            const QString cid = m_parts.at(m_part).toMap().value("cid").toString();
            m_cachePath = QFileInfo(QString("data/video-cache/%1-%2-%3.mp4").arg(m_bvid, cid).arg(actual)).absoluteFilePath();
            emit qualityResolved(m_quality, actual, data.value("support_formats").toList(), data.value("accept_quality").toList());
        }
        if(!m_downloadFirst && stream.value("size").toLongLong()>0){
            m_waitingStream=true;const QString key=m_bvid+"-"+m_parts.at(m_part).toMap().value("cid").toString()+"-"+data.value("quality").toString();
            emit configureStream(media,stream.value("size").toLongLong(),key,++m_streamSerial);
            m_status=QString::fromUtf8("正在准备流式播放…");emit changed();return;
        }
        if (stream.value("size").toLongLong() > MaxVideoBytes) { fail(QString::fromUtf8("完整缓存超过256 MB，请使用边播边缓冲")); return; }
        download(media); return;
    }
    emit changed();
}
void Controller::remember(const QVariantMap &video)
{
    for (int i = m_recent.size() - 1; i >= 0; --i)
        if (m_recent.at(i).toMap().value("bvid") == video.value("bvid")) m_recent.removeAt(i);
    m_recent.prepend(video);
    while (m_recent.size() > 50) m_recent.removeLast();
    m_settings.setValue("history", m_recent);
}
void Controller::trimCache()
{
    const QFileInfoList files = QDir("data/video-cache").entryInfoList(QStringList() << "*.mp4", QDir::Files, QDir::Time);
    int retained = 0;
    const int othersAllowed = QFileInfo(m_cachePath).isFile() ? 1 : 2;
    for (int i = 0; i < files.size(); ++i) {
        if (files.at(i).absoluteFilePath() == m_cachePath) continue;
        if (retained < othersAllowed) ++retained;
        else QFile::remove(files.at(i).absoluteFilePath());
    }
}
