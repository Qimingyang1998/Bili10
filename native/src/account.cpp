#include "account.h"
#include "biliapi.h"
#include "qrcodegen.h"
#include <bb/data/JsonDataAccess>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QtGui/QImage>
#include <QtGui/QPainter>
#include <QtNetwork/QNetworkRequest>

Account::Account(QNetworkAccessManager *network,QObject *parent)
    : QObject(parent),m_network(network),m_reply(0),m_pageOpen(false),m_scanned(false),m_loggedIn(false),m_sequence(0),m_expires(0),m_operation(User)
{
    m_status=QString::fromUtf8("尚未验证登录状态");
    m_poll.setSingleShot(true); m_timeout.setSingleShot(true);
    connect(&m_poll,SIGNAL(timeout()),this,SLOT(poll()));
    connect(&m_timeout,SIGNAL(timeout()),this,SLOT(timedOut()));
}
void Account::stopRequest() {
    m_timeout.stop();
    if(m_reply){ disconnect(m_reply,0,this,0);m_reply->abort();m_reply->deleteLater();m_reply=0; }
}
void Account::enterPage() {
    m_pageOpen = true;
    if (!m_loggedIn && !busy()) refresh();
}
void Account::leavePage() {
    m_pageOpen = false;
    if (m_operation != User) cancelLogin();
}
void Account::cancelLogin() {
    m_scanned = false;
    m_poll.stop();stopRequest();m_key.clear();m_qrImage.clear();
    if(!m_qrPath.isEmpty())QFile::remove(m_qrPath);
    m_qrPath.clear();emit changed();
}
void Account::logout() {
    cancelLogin();static_cast<CookieJar*>(m_network->cookieJar())->clearSession();
    m_loggedIn=false;m_summary.clear();m_name.clear();m_avatar.clear();m_mid.clear();m_status=QString::fromUtf8("已退出本机登录");emit changed();if(m_pageOpen)login();
}
void Account::refresh() { cancelLogin();send(QUrl("https://api.bilibili.com/x/web-interface/nav"),User); }
void Account::login() {
    cancelLogin();m_status=QString::fromUtf8("正在申请登录二维码…");
    send(QUrl("https://passport.bilibili.com/x/passport-login/web/qrcode/generate"),Generate);
}
void Account::send(const QUrl &url,Operation op) {
    stopRequest();m_operation=op;m_body.clear();
    QNetworkRequest request(url);request.setRawHeader("User-Agent","Mozilla/5.0");
    request.setRawHeader("Referer","https://www.bilibili.com/");request.setRawHeader("Accept-Encoding","identity");
    m_reply=m_network->get(request);m_reply->setReadBufferSize(65536);
    connect(m_reply,SIGNAL(readyRead()),this,SLOT(readData()));
    connect(m_reply,SIGNAL(finished()),this,SLOT(finished()));m_timeout.start(20000);emit changed();
}
void Account::readData() {
    if(!m_reply)return;
    m_body+=m_reply->readAll();
    if(m_body.size()>256*1024){cancelLogin();m_status=QString::fromUtf8("账号接口响应过大");emit changed();}
}
void Account::timedOut(){cancelLogin();m_status=QString::fromUtf8("账号连接超时，请检查网络后重试");emit changed();}
void Account::poll() {
    if(m_key.isEmpty())return;
    if(QDateTime::currentDateTime().toTime_t()>=m_expires){cancelLogin();m_status=QString::fromUtf8("二维码已过期，请重新申请");emit changed();return;}
    QUrl url("https://passport.bilibili.com/x/passport-login/web/qrcode/poll");url.addQueryItem("qrcode_key",m_key);send(url,Poll);
}
void Account::finished() {
    if(!m_reply)return;
    readData();if(!m_reply)return;
    const bool ok=m_reply->error()==QNetworkReply::NoError && m_reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt()==200;
    const QByteArray body=m_body;stopRequest();
    if(!ok){cancelLogin();m_status=QString::fromUtf8("账号 HTTPS 请求失败，请检查手机日期和网络");emit changed();return;}
    bb::data::JsonDataAccess json;const QVariantMap result=json.loadFromBuffer(body).toMap();
    const QVariantMap data=result.value("data").toMap();
    if(json.hasError() || !result.contains("code")){cancelLogin();m_status=QString::fromUtf8("账号接口返回无效数据");emit changed();return;}
    if(m_operation==User) {
        const int resultCode = result.value("code").toInt();
        if (resultCode != 0 && resultCode != -101) {
            m_status = QString::fromUtf8("账号验证失败，请重试"); emit changed(); return;
        }
        m_loggedIn=result.value("code").toInt()==0 && data.value("isLogin").toBool();
        m_name=m_loggedIn?data.value("uname").toString():QString();
        m_avatar = m_loggedIn ? BiliApi::secureMediaUrl(data.value("face").toString()).toString() : QString();
        m_mid=m_loggedIn?QString::number(data.value("mid").toLongLong()):QString();
        m_summary.clear();
        if (m_loggedIn) {
            const QVariantMap levels = data.value("level_info").toMap();
            QStringList items;
            if (levels.contains("current_level")) items << QString("LV%1").arg(levels.value("current_level").toInt());
            if (data.value("vipStatus").toInt() == 1)
                items << (data.value("vipType").toInt() == 2 ? QString::fromUtf8("年度大会员") : QString::fromUtf8("大会员"));
            if (data.contains("money")) items << QString::fromUtf8("硬币 %1").arg(data.value("money").toString());
            m_summary = items.join("   ");
        } else if (m_pageOpen) {
            login(); return;
        }
        m_status=m_loggedIn?QString::fromUtf8("已登录：")+m_name:QString::fromUtf8("未登录，请扫码登录");
    } else if(result.value("code").toInt()!=0) {
        cancelLogin();
        m_status=QString::fromUtf8("登录请求失败，请稍后重试");
    } else if(m_operation==Generate) {
        m_key=data.value("qrcode_key").toString();const QUrl url(data.value("url").toString());
        if(m_key.isEmpty() || !BiliApi::loginUrlAllowed(url)){m_key.clear();m_status=QString::fromUtf8("登录二维码数据无效");emit changed();return;}
        uint8_t temporary[qrcodegen_BUFFER_LEN_FOR_VERSION(20)],qr[qrcodegen_BUFFER_LEN_FOR_VERSION(20)];
        if(!qrcodegen_encodeText(url.toEncoded().constData(),temporary,qr,qrcodegen_Ecc_MEDIUM,1,20,qrcodegen_Mask_AUTO,true)){m_status=QString::fromUtf8("无法生成二维码");emit changed();return;}
        const int size=qrcodegen_getSize(qr),scale=m_pageOpen ? qMax(1,720/(size+8)) : 6;
        QImage image((size+8)*scale,(size+8)*scale,QImage::Format_RGB32);image.fill(0xffffffff);
        QPainter painter(&image);
        for(int y=0;y<size;++y)for(int x=0;x<size;++x)if(qrcodegen_getModule(qr,x,y))painter.fillRect((x+4)*scale,(y+4)*scale,scale,scale,Qt::black);
        painter.end();m_qrPath=QFileInfo(QString("data/login-qr-%1.png").arg(++m_sequence)).absoluteFilePath();
        if(!image.save(m_qrPath,"PNG")){m_status=QString::fromUtf8("无法保存二维码");emit changed();return;}
        QFile::setPermissions(m_qrPath,QFile::ReadOwner|QFile::WriteOwner);
        m_qrImage=QUrl::fromLocalFile(m_qrPath).toString();m_expires=QDateTime::currentDateTime().toTime_t()+180;
        m_status=QString::fromUtf8("请用另一台设备上的哔哩哔哩扫描，并确认登录");m_poll.start(3000);
    } else {
        const int code=data.value("code").toInt();
        if(!data.contains("code")){cancelLogin();m_status=QString::fromUtf8("扫码状态无效");}
        else if(code==0){
            const bool saved=static_cast<CookieJar*>(m_network->cookieJar())->persist();
            cancelLogin();send(QUrl("https://api.bilibili.com/x/web-interface/nav"),User);
            if(!saved)m_status=QString::fromUtf8("已确认扫码，但登录状态无法保存");return;
        } else if(code==86038){cancelLogin();m_status=QString::fromUtf8("二维码已过期，请重新申请");}
        else if(code==86090 || code==86101){m_scanned=code==86090;m_status=code==86090?QString::fromUtf8("已扫码，请在哔哩哔哩上确认登录"):QString::fromUtf8("等待扫码…");m_poll.start(3000);}
        else { cancelLogin(); m_status=QString::fromUtf8("扫码登录未完成，请重新申请"); }
    }
    emit changed();
}
