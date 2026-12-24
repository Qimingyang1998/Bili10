#include "discussion.h"
#include "biliapi.h"
#include <bb/data/JsonDataAccess>
#include <QDateTime>
#include <QFileInfo>
#include <QXmlStreamReader>
#include <zlib.h>
#include <cstring>

static const int MaxBytes = 3*1024*1024;
static QString trText(const char *s) { return QString::fromUtf8(s); }

Discussion::Discussion(QNetworkAccessManager *network)
    : net(network),comments(0),dm(0),main(this),thread(this),page(1),
      show(false),byTime(false),mainMore(true),threadMore(false),gettingKey(false)
{
    commentTimer.setSingleShot(true);
    dmTimer.setSingleShot(true);
    connect(&commentTimer,SIGNAL(timeout()),this,SLOT(commentsTimeout()));
    connect(&dmTimer,SIGNAL(timeout()),this,SLOT(overlayTimeout()));
}
Discussion::~Discussion() { cancel(comments); cancel(dm); }
void Discussion::cancel(QNetworkReply *&r)
{
    if (&r == &comments) commentTimer.stop(); else dmTimer.stop();
    if (!r) return;
    disconnect(r,0,this,0);
    r->abort(); r->deleteLater(); r=0;
}
void Discussion::clearVideo()
{
    cancel(comments); cancel(dm);
    aid.clear(); cid.clear(); lines.clear(); main.clear(); thread.clear();
    ids.clear(); offset.clear(); root.clear(); message.clear();
    show=false; byTime=false; mainMore=true; threadMore=false;
    emit changed(); emit overlayChanged();
}
void Discussion::setVideo(const QString &value) { clearVideo(); aid=value; }
void Discussion::setPart(const QString &value)
{
    if (cid==value) return;
    cancel(dm); cid=value; lines.clear(); emit overlayChanged();
    if (show) loadOverlay();
}
void Discussion::request(const QUrl &url, bool overlay)
{
    QNetworkRequest req(url);
    req.setRawHeader("User-Agent","Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 Chrome/120.0.0.0 Safari/537.36");
    req.setRawHeader("Referer","https://www.bilibili.com/");
    req.setRawHeader("Accept-Encoding","identity");
    QNetworkReply *r=net->get(req);
    if (overlay) { dm=r; dmTimer.start(16000); }
    else { comments=r; commentTimer.start(16000); }
    r->setReadBufferSize(MaxBytes+1);
    connect(r,SIGNAL(readyRead()),this,SLOT(limit()));
    connect(r,SIGNAL(finished()),this,SLOT(finished()));
}
void Discussion::limit()
{
    QNetworkReply *r=qobject_cast<QNetworkReply*>(sender());
    if (r && r->bytesAvailable()>MaxBytes) r->abort();
}
void Discussion::commentsTimeout()
{
    cancel(comments); message=trText("评论加载超时，点刷新重试"); emit changed();
}
void Discussion::overlayTimeout()
{
    cancel(dm); show=false; emit overlayChanged(); emit notice(trText("弹幕加载超时"));
}
void Discussion::open(bool newest)
{
    cancel(comments);
    root.clear(); offset.clear(); main.clear(); thread.clear(); ids.clear();
    byTime=newest; mainMore=true; loadComments();
}
void Discussion::expand(const QString &id)
{
    if (inThread() || !ids.contains(id)) return;
    cancel(comments); root=id; page=1; thread.clear(); threadMore=true; loadComments();
}
void Discussion::collapse()
{
    cancel(comments); root.clear(); thread.clear(); message.clear(); emit changed();
}
void Discussion::more() { if (!loading() && hasMore()) loadComments(); }
void Discussion::loadComments()
{
    if (aid.toLongLong()<=0) { message=trText("无法获取视频编号"); emit changed(); return; }
    gettingKey=false;
    QUrl url("https://api.bilibili.com");
    if (inThread()) {
        url.setPath("/x/v2/reply/reply");
        url.addQueryItem("oid",aid); url.addQueryItem("type","1");
        url.addQueryItem("root",root); url.addQueryItem("pn",QString::number(page)); url.addQueryItem("ps","10");
    } else if (key.isEmpty()) {
        gettingKey=true; url.setPath("/x/web-interface/nav");
    } else {
        url.setPath("/x/v2/reply/wbi/main");
        QMap<QString,QString> args;
        args["oid"]=aid; args["type"]="1"; args["plat"]="1";
        args["mode"]=byTime?"2":"3"; args["web_location"]="1315875";
        QString escaped=offset;
        escaped.replace("\\","\\\\").replace("\"","\\\"");
        args["pagination_str"]="{\"offset\":\""+escaped+"\"}";
        url.setEncodedQuery(BiliApi::signedQuery(args,key,QDateTime::currentDateTime().toTime_t()));
    }
    request(url,false); message=trText("正在加载…"); emit changed();
}
void Discussion::finished()
{
    QNetworkReply *r=qobject_cast<QNetworkReply*>(sender());
    if (!r || (r!=dm && r!=comments)) return;
    const bool overlay=r==dm;
    const bool ok=r->error()==QNetworkReply::NoError && r->bytesAvailable()<=MaxBytes;
    const QByteArray bytes=ok?r->readAll():QByteArray();
    if (overlay) { dm=0; dmTimer.stop(); } else { comments=0; commentTimer.stop(); }
    r->deleteLater();
    if (overlay) parseOverlay(bytes);
    else parseComments(bytes);
}
void Discussion::parseComments(const QByteArray &bytes)
{
    bb::data::JsonDataAccess json;
    const QVariantMap result=json.loadFromBuffer(BiliApi::preserveContentIds(bytes)).toMap();
    const QVariantMap data=result.value("data").toMap();
    if (gettingKey) {
        const QVariantMap keys=data.value("wbi_img").toMap();
        key=BiliApi::mixinKey(QFileInfo(QUrl(keys.value("img_url").toString()).path()).baseName(),
                            QFileInfo(QUrl(keys.value("sub_url").toString()).path()).baseName());
        if (!key.isEmpty()) { loadComments(); return; }
    }
    if (gettingKey || json.hasError() || result.value("code",-1).toInt()!=0 || data.contains("v_voucher")) {
        if (result.value("code").toInt()==-403) key.clear();
        message=result.value("message").toString().left(48);
        if (message.isEmpty() || message=="0") message=trText("评论不可用，点刷新重试");
        emit changed(); return;
    }
    QVariantList additions;
    const QVariantList replies=data.value("replies").toList();
    if (inThread() && page==1 && !data.value("root").toMap().isEmpty())
        additions << data.value("root");
    additions+=replies;
    QVariantList rowsToAdd;
    foreach (const QVariant &value,additions) {
        const QVariantMap raw=value.toMap();
        const QString id=raw.value("rpid_str",raw.value("rpid")).toString();
        if (id.isEmpty() || (!inThread() && ids.contains(id))) continue;
        if (!inThread()) ids.insert(id);
        QVariantMap item;
        item["rid"]=id;
        item["author"]=raw.value("member").toMap().value("uname").toString().left(50);
        item["body"]=raw.value("content").toMap().value("message").toString().left(2000);
        item["likes"]=raw.value("like").toInt();
        item["count"]=inThread()?0:raw.value("rcount").toInt();
        rowsToAdd<<item;
    }
    if (inThread()) {
        thread.append(rowsToAdd);
        threadMore=!replies.isEmpty() && page*10<data.value("page").toMap().value("count").toInt() && page<40;
        ++page;
    } else {
        main.append(rowsToAdd);
        const QVariantMap cursor=data.value("cursor").toMap();
        const QString next=cursor.value("pagination_reply").toMap().value("next_offset").toString();
        mainMore=!cursor.value("is_end").toBool() && next!=offset && !next.isEmpty() && ids.size()<400;
        offset=next;
    }
    message.clear();
    if (rowsToAdd.isEmpty() && (inThread()?page==2:ids.isEmpty())) message=trText("暂无评论");
    emit changed();
}
void Discussion::toggle()
{
    show=!show; emit overlayChanged();
    if (!show) cancel(dm);
    else if (lines.isEmpty() && !cid.isEmpty()) loadOverlay();
}
void Discussion::loadOverlay()
{
    QUrl url("https://api.bilibili.com/x/v1/dm/list.so");
    url.addQueryItem("oid",cid); request(url,true);
}
QString Discussion::bullet(int second) const { return show?lines.value(second):QString(); }
static QByteArray unpack(const QByteArray &bytes)
{
    if (bytes.trimmed().startsWith('<') || bytes.startsWith("\xef\xbb\xbf")) return bytes;
    for (int mode=0;mode<2;++mode) {
        z_stream z;
        memset(&z,0,sizeof(z));
        if (inflateInit2(&z,mode?47:-15)!=Z_OK) continue;
        z.next_in=(Bytef*)bytes.constData(); z.avail_in=bytes.size();
        QByteArray out;
        int rc;
        do {
            char block[16384];
            z.next_out=(Bytef*)block; z.avail_out=sizeof(block);
            rc=inflate(&z,Z_NO_FLUSH);
            out.append(block,int(sizeof(block)-z.avail_out));
        } while (rc==Z_OK && out.size()<MaxBytes);
        inflateEnd(&z);
        if (rc==Z_STREAM_END && out.size()<=MaxBytes) return out;
    }
    return QByteArray();
}
void Discussion::parseOverlay(const QByteArray &bytes)
{
    QXmlStreamReader xml(unpack(bytes));
    int count=0;
    while (!xml.atEnd() && count<6000) {
        xml.readNext();
        if (xml.isDTD()) { lines.clear(); break; }
        if (!xml.isStartElement() || xml.name()!="d") continue;
        ++count;
        const QStringList fields=xml.attributes().value("p").toString().split(',');
        bool ok=false;
        const double time=fields.value(0).toDouble(&ok);
        const int mode=fields.value(1).toInt();
        if (!ok || !(time>=0 && time<86400) || mode<1 || mode>6) continue;
        const int sec=int(time);
        if (lines.contains(sec)) continue;
        const QString text=xml.readElementText().simplified().left(36);
        if (!text.isEmpty()) lines.insert(sec,text);
    }
    if (lines.isEmpty()) {
        show=false;
        emit notice(xml.hasError()?trText("弹幕暂时不可用"):trText("本集暂无弹幕"));
    } else {
        emit notice(trText("弹幕已开启"));
    }
    emit overlayChanged();
}
