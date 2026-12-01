#include "biliapi.h"
#include <QCoreApplication>
#include <iostream>
#include "cookiejar.h"
#include "qrcodegen.h"
#include <QTemporaryFile>
#include <QDir>
#define CHECK(expr) do { if (!(expr)) { std::cerr << "FAIL line " << __LINE__ << ": " << #expr << std::endl; return 1; } } while (0)
int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    const QString key = BiliApi::mixinKey("7cd084941338484aae1ad9425b84077c", "4932caff0ff746eab6f01bf08b70ac45");
    CHECK(key == "ea1db124af3c7062474693fa704f4ff8");
    CHECK(BiliApi::mixinKey("short", "bad").isEmpty());
    QMap<QString, QString> args;
    args["foo"] = "114"; args["bar"] = "514"; args["baz"] = "1919810";
    CHECK(BiliApi::signedQuery(args, key, 1702204169) == "bar=514&baz=1919810&foo=114&wts=1702204169&w_rid=6149fdadf571698ca7e6a567265cd0ee");
    args.clear(); args["keyword"] = QString::fromUtf8("黑莓 Q10!'()*");
    const QByteArray encoded = BiliApi::signedQuery(args, key, 1702204169);
    CHECK(encoded.startsWith("keyword=%E9%BB%91%E8%8E%93%20Q10&wts="));
    CHECK(BiliApi::signedQuery(args, "", 1702204169).isEmpty());
    CHECK(BiliApi::extractBvid("https://www.bilibili.com/video/BV1xx411c7mD/?p=1") == "BV1xx411c7mD");
    CHECK(BiliApi::extractBvid("BV1xx411c7mDextra").isEmpty());
    CHECK(BiliApi::extractBvid("bv1xx411c7mD").isEmpty());
    CHECK(BiliApi::mediaUrlAllowed(QUrl("https://upos-test.bilivideo.com/video.mp4?sign=123")));
    CHECK(!BiliApi::mediaUrlAllowed(QUrl("https://bilivideo.com.evil.example/video.mp4")));
    CHECK(!BiliApi::mediaUrlAllowed(QUrl("https://user@upos-test.bilivideo.com/video.mp4")));
    CHECK(!BiliApi::mediaUrlAllowed(QUrl("https://upos-test.bilivideo.com:8443/video.mp4")));
    CHECK(!BiliApi::mediaUrlAllowed(QUrl("http://upos-test.bilivideo.com/video.mp4")));
    CHECK(!BiliApi::mediaUrlAllowed(QUrl("https://127.0.0.1/video.mp4")));
    CHECK(BiliApi::secureMediaUrl("http://upos-test.bilivideo.com:80/video.mp4").toString() == "https://upos-test.bilivideo.com/video.mp4");
    CHECK(BiliApi::loginUrlAllowed(QUrl("https://account.bilibili.com/h5/account-h5/auth/scan-web")));
    CHECK(BiliApi::loginUrlAllowed(QUrl("https://passport.bilibili.com/h5-app/passport/login/scan")));
    CHECK(!BiliApi::loginUrlAllowed(QUrl("https://account.bilibili.com.evil.example/")));
    CHECK(!BiliApi::loginUrlAllowed(QUrl("http://account.bilibili.com/")));
    CHECK(!BiliApi::loginUrlAllowed(QUrl("https://user@account.bilibili.com/")));
    qint64 start=0,end=0;
    CHECK(BiliApi::byteRange("",100,&start,&end) && start==0 && end==99);
    CHECK(BiliApi::byteRange("bytes=10-20",100,&start,&end) && start==10 && end==20);
    CHECK(BiliApi::byteRange("bytes=-20",100,&start,&end) && start==80 && end==99);
    CHECK(BiliApi::byteRange("bytes=95-999",100,&start,&end) && start==95 && end==99);
    CHECK(!BiliApi::byteRange("bytes=10-5",100,&start,&end));
    CHECK(!BiliApi::byteRange("bytes=0-1,3-4",100,&start,&end));
    CHECK(!BiliApi::byteRange("bytes=99999999999999999999-",100,&start,&end));
    QVariantMap first,second;first["bvid"]="BV1xx411c7mD";second["bvid"]="BV1ER1XzLELL";
    QVariantList oldPage;oldPage<<first;QVariantList newPage;newPage<<first<<second<<second;
    const QVariantList delta=BiliApi::uniquePage(oldPage,newPage);
    CHECK(delta.size()==1 && delta.first().toMap().value("bvid")==second.value("bvid"));
    const QMap<QString,QString> recommendArgs=BiliApi::recommendationParameters(2,"av_123,av_456");
    CHECK(recommendArgs.value("fresh_idx")=="2" && recommendArgs.value("brush")=="2");
    CHECK(recommendArgs.value("fresh_idx_1h")=="2" && recommendArgs.value("ps")=="12");
    CHECK(recommendArgs.value("last_showlist")=="av_123,av_456");
    CHECK(BiliApi::recommendationParameters(0,QString()).value("fresh_idx")=="1");
    CHECK(!BiliApi::recommendationParameters(1,QString()).contains("last_showlist"));
    CHECK(BiliApi::signedQuery(recommendArgs,key,1702204169).contains("last_showlist=av_123%2Cav_456"));
    QVariantMap recommended,owner,stat,recommendData;
    owner["name"]="Account specific creator";stat["view"]=456;
    recommended["goto"]="av";recommended["bvid"]="BV1xx411c7mD";recommended["id"]=QString("117703310319066");
    recommended["title"]="Personal feed";recommended["pic"]="http://i0.hdslb.com/bfs/archive/test.jpg";
    recommended["duration"]=90;recommended["owner"]=owner;recommended["stat"]=stat;
    QVariantMap live=recommended,ad=recommended,businessAd=recommended,invalid=recommended;
    live["goto"]="live";ad["is_ad"]=true;businessAd["business_info"]=owner;invalid["bvid"]="invalid";
    QVariantList recommendRows;recommendRows<<recommended<<live<<ad<<businessAd<<invalid<<recommended;
    recommendData["item"]=recommendRows;recommendData["mid"]=12345;
    CHECK(BiliApi::recommendationMatchesAccount(recommendData,"12345"));
    CHECK(!BiliApi::recommendationMatchesAccount(recommendData,"54321"));
    CHECK(!BiliApi::recommendationMatchesAccount(recommendData,QString()));
    QVariantMap visitor=recommendData;visitor["mid"]=0;
    CHECK(!BiliApi::recommendationMatchesAccount(visitor,"12345"));
    visitor.remove("mid");CHECK(!BiliApi::recommendationMatchesAccount(visitor,"12345"));
    const QVariantList personalItems=BiliApi::recommendationItems(recommendData);
    CHECK(personalItems.size()==1);
    CHECK(personalItems.first().toMap().value("author")==owner.value("name"));
    CHECK(personalItems.first().toMap().value("pic").toString().startsWith("https://"));
    CHECK(personalItems.first().toMap().value("subtitle").toString().contains("1:30"));
    CHECK(BiliApi::recommendationShowlist(personalItems)=="av_117703310319066");
    QVariantList seen;for(int i=1;i<=35;++i){QVariantMap item;item["recommendation_id"]=QString::number(i);seen<<item;}
    CHECK(BiliApi::recommendationShowlist(seen).split(',').size()==30);
    CHECK(BiliApi::recommendationShowlist(seen).startsWith("av_6,"));
    CHECK(BiliApi::plainText("<em>Q10</em> &amp; BB10") == "Q10 & BB10");
    QVariantMap preview;preview["pic"]="//i0.hdslb.com/example.jpg";
    CHECK(BiliApi::videoItem(preview).value("pic").toString()=="https://i0.hdslb.com/example.jpg");
    CHECK(BiliApi::preserveContentIds("{\"cid\":12345678901234567,\"pages\":[{\"cid\":62131}]}") ==
        "{\"cid\":\"12345678901234567\",\"pages\":[{\"cid\":\"62131\"}]}");
    CHECK(BiliApi::preserveContentIds("{\"cid\":\"12345678901234567\"}") == "{\"cid\":\"12345678901234567\"}");
    CHECK(BiliApi::preserveContentIds("{\"cursor\":{\"max\":12345678901234567,\"view_at\":1702204169}}") ==
        "{\"cursor\":{\"max\":\"12345678901234567\",\"view_at\":\"1702204169\"}}");
    CHECK(BiliApi::preserveContentIds("{\"title\":\"\\\"cid\\\":123\"}") == "{\"title\":\"\\\"cid\\\":123\"}");
    uint8_t scratch[qrcodegen_BUFFER_LEN_FOR_VERSION(20)],qr[qrcodegen_BUFFER_LEN_FOR_VERSION(20)];
    CHECK(qrcodegen_encodeText("https://passport.bilibili.com/h5-app/passport/login/scan?qrcode_key=test-only-not-a-login",scratch,qr,qrcodegen_Ecc_MEDIUM,1,20,qrcodegen_Mask_AUTO,true));
    CHECK(qrcodegen_getSize(qr)>=21 && qrcodegen_getSize(qr)<=97);
    QTemporaryFile temp;CHECK(temp.open());const QString work=temp.fileName()+"-cookie-test";
    const QString previous=QDir::currentPath();CHECK(QDir().mkpath(work+"/data"));CHECK(QDir::setCurrent(work));
    CookieJar jar;QNetworkCookie session("SESSDATA","unit-test-not-a-real-session");session.setDomain(".bilibili.com");session.setPath("/");session.setSecure(true);
    CHECK(jar.setCookiesFromUrl(QList<QNetworkCookie>()<<session,QUrl("https://passport.bilibili.com/")));
    CHECK(jar.persist());CookieJar restored;
    CHECK(restored.cookiesForUrl(QUrl("https://api.bilibili.com/")).size()==1);
    CHECK(restored.cookiesForUrl(QUrl("https://i0.hdslb.com/")).isEmpty());
    CHECK(restored.cookiesForUrl(QUrl("http://api.bilibili.com/")).isEmpty());
    CHECK(!(QFile::permissions("data/session.cookies") & (QFile::ReadOther|QFile::WriteOther)));
    restored.clearSession();CHECK(!QFile::exists("data/session.cookies"));
    CHECK(restored.cookiesForUrl(QUrl("https://api.bilibili.com/")).isEmpty());
    CHECK(QDir::setCurrent(previous));QDir().rmdir(work+"/data");QDir().rmdir(work);
    std::cout << "PASS API boundaries, large IDs, preview metadata, QR capacity and private cookie persistence/logout" << std::endl;
    return 0;
}
