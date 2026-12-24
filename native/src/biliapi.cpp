#include "biliapi.h"
#include <QCryptographicHash>
#include <QRegExp>
#include <QSet>
#include <QStringList>

bool BiliApi::byteRange(const QByteArray &header,qint64 total,qint64 *start,qint64 *end)
{
    if(total<=0)return false;
    *start=0;*end=total-1;if(header.isEmpty())return true;
    QRegExp range("bytes=([0-9]*)-([0-9]*)");
    if(!range.exactMatch(QString::fromLatin1(header)))return false;
    bool ok=false;
    if(range.cap(1).isEmpty()){
        const qint64 suffix=range.cap(2).toLongLong(&ok);if(!ok || suffix<=0)return false;
        *start=qMax(qint64(0),total-suffix);return true;
    }
    *start=range.cap(1).toLongLong(&ok);if(!ok || *start<0 || *start>=total)return false;
    if(!range.cap(2).isEmpty()){
        *end=range.cap(2).toLongLong(&ok);if(!ok || *end<*start)return false;*end=qMin(*end,total-1);
    }
    return true;
}
QVariantList BiliApi::uniquePage(const QVariantList &existing,const QVariantList &incoming)
{
    QSet<QString> known;QVariantList result;
    for(int i=0;i<existing.size();++i)known.insert(existing.at(i).toMap().value("bvid").toString());
    for(int i=0;i<incoming.size();++i){const QVariantMap item=incoming.at(i).toMap();const QString bvid=item.value("bvid").toString();
        if(!extractBvid(bvid).isEmpty() && !known.contains(bvid)){known.insert(bvid);result<<item;}}
    return result;
}

QMap<QString, QString> BiliApi::recommendationParameters(int refreshIndex, const QString &lastShowlist)
{
    QMap<QString, QString> args;
    const QString index = QString::number(qMax(1, refreshIndex));
    args["fresh_idx"] = index; args["fresh_idx_1h"] = index; args["brush"] = index;
    args["ps"] = "12"; args["fresh_type"] = "4"; args["feed_version"] = "V8";
    args["homepage_ver"] = "1"; args["web_location"] = "1430650";
    if (!lastShowlist.isEmpty()) args["last_showlist"] = lastShowlist;
    return args;
}

bool BiliApi::recommendationMatchesAccount(const QVariantMap &data, const QString &mid)
{
    return mid.toLongLong() > 0 && data.contains("mid") &&
        QString::number(data.value("mid").toLongLong()) == mid;
}

QVariantList BiliApi::recommendationItems(const QVariantMap &data)
{
    const QVariantList rows = data.value("item").toList();
    QVariantList items;
    for (int i = 0; i < rows.size(); ++i) {
        const QVariantMap raw = rows.at(i).toMap();
        if (raw.value("goto").toString() != "av" || raw.value("is_ad").toBool() ||
            !raw.value("business_info").toMap().isEmpty() || !raw.value("ad_info").toMap().isEmpty()) continue;
        QVariantMap item = videoItem(raw);
        if (extractBvid(item.value("bvid").toString()).isEmpty()) continue;
        item["recommendation_id"] = QString::number(raw.value("id").toLongLong());
        items << item;
    }
    return uniquePage(QVariantList(), items);
}

QString BiliApi::recommendationShowlist(const QVariantList &items)
{
    QStringList ids;
    for (int i = qMax(0, items.size() - 30); i < items.size(); ++i) {
        const QString id = items.at(i).toMap().value("recommendation_id").toString();
        if (QRegExp("[1-9][0-9]{0,18}").exactMatch(id) && id.toLongLong() > 0) ids << "av_" + id;
    }
    return ids.join(",");
}

QString BiliApi::mixinKey(const QString &imageKey, const QString &subKey)
{
    static const int order[] = {46,47,18,2,53,8,23,32,15,50,10,31,58,3,45,35,
        27,43,5,49,33,9,42,19,29,28,14,39,12,38,41,13,37,48,7,16,24,55,40,
        61,26,17,0,1,60,51,30,4,22,25,54,21,56,59,6,63,57,62,11,36,20,34,44,52};
    if (!QRegExp("[a-fA-F0-9]{32}").exactMatch(imageKey) ||
        !QRegExp("[a-fA-F0-9]{32}").exactMatch(subKey)) return QString();
    const QString raw = imageKey + subKey;
    QString mixed;
    for (int i = 0; i < 32; ++i) mixed += raw.at(order[i]);
    return mixed;
}

QByteArray BiliApi::signedQuery(QMap<QString, QString> parameters, const QString &key, qint64 timestamp)
{
    if (key.size() != 32 || timestamp <= 0) return QByteArray();
    parameters.remove("w_rid"); parameters["wts"] = QString::number(timestamp);
    QByteArray query;
    for (QMap<QString, QString>::const_iterator it = parameters.constBegin(); it != parameters.constEnd(); ++it) {
        QString value = it.value(); value.remove(QRegExp("[!'()*]"));
        if (!query.isEmpty()) query += '&';
        query += QUrl::toPercentEncoding(it.key()) + '=' + QUrl::toPercentEncoding(value);
    }
    return query + "&w_rid=" + QCryptographicHash::hash(query + key.toLatin1(), QCryptographicHash::Md5).toHex();
}

QString BiliApi::extractBvid(const QString &text)
{
    if (text.size() > 2048) return QString();
    QRegExp bv("BV[A-Za-z0-9]{10}(?![A-Za-z0-9])");
    return bv.indexIn(text) >= 0 ? bv.cap(0) : QString();
}

bool BiliApi::mediaUrlAllowed(const QUrl &url)
{
    const QString host = url.host().toLower();
    return url.isValid() && url.scheme() == "https" && url.userInfo().isEmpty() &&
        url.fragment().isEmpty() && (url.port(-1) == -1 || url.port() == 443) &&
        (host.endsWith(".bilivideo.com") || host.endsWith(".bilivideo.cn") || host.endsWith(".hdslb.com"));
}

QUrl BiliApi::secureMediaUrl(const QString &text)
{
    QUrl url(text);
    if (url.scheme() == "http") { url.setScheme("https"); if (url.port(-1) == 80) url.setPort(-1); }
    return mediaUrlAllowed(url) ? url : QUrl();
}

bool BiliApi::loginUrlAllowed(const QUrl &url)
{
    return url.isValid() && url.scheme()=="https" && url.userInfo().isEmpty() && url.fragment().isEmpty() &&
        url.port(443)==443 && url.toEncoded().size()<=1024 &&
        (url.host()=="passport.bilibili.com" || url.host()=="account.bilibili.com");
}

QString BiliApi::plainText(const QString &text)
{
    QString result = text; result.remove(QRegExp("<[^>]*>"));
    return result.replace("&amp;", "&").replace("&lt;", "<").replace("&gt;", ">")
        .replace("&quot;", "\"").replace("&#39;", "'").left(2000);
}

QByteArray BiliApi::preserveContentIds(const QByteArray &json)
{
    // Keep large integer IDs out of QVariant's floating-point conversion path.
    QString text = QString::fromUtf8(json);
    text.replace(QRegExp("(\"(?:cid|max|view_at|oid|aid|rpid)\"\\s*:\\s*)([0-9]+)(\\s*[,}])"), "\\1\"\\2\"\\3");
    return text.toUtf8();
}

QVariantMap BiliApi::videoItem(const QVariantMap &raw)
{
    QVariantMap item;
    item["bvid"] = raw.value("bvid"); item["title"] = plainText(raw.value("title").toString());
    QString picture = raw.value("pic").toString();
    if (picture.startsWith("//")) picture = "https:" + picture;
    item["pic"] = secureMediaUrl(picture).toString();
    item["author"] = raw.contains("owner") ? raw.value("owner").toMap().value("name") : raw.value("author");
    item["duration"] = raw.value("duration").toString();
    item["views"] = raw.contains("stat") ? raw.value("stat").toMap().value("view") : raw.value("play");
    QString duration=item.value("duration").toString();
    if(!duration.contains(':')){const qint64 seconds=duration.toLongLong();duration=QString("%1:%2").arg(seconds/60).arg(seconds%60,2,10,QChar('0'));}
    QString subtitle=duration;
    if(item.value("views").isValid() && !item.value("views").isNull()){
        bool numeric=false;const qint64 views=item.value("views").toString().toLongLong(&numeric);
        const QString count=numeric?(views>=10000?QString::number(views/10000.0,'f',1)+QString::fromUtf8("万"):QString::number(views)):item.value("views").toString();
        subtitle=count+QString::fromUtf8("播放 · ")+duration;
    }
    item["subtitle"]=subtitle;
    return item;
}
