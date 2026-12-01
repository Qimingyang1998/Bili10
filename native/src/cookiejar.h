#ifndef BILI10_COOKIEJAR_H
#define BILI10_COOKIEJAR_H
#include <QtNetwork/QNetworkCookieJar>
#include <QtNetwork/QNetworkCookie>
#include <QFile>
#include <QDataStream>
class CookieJar : public QNetworkCookieJar {
public:
    explicit CookieJar(QObject *parent = 0) : QNetworkCookieJar(parent) {
        QFile file("data/session.cookies");
        if (!file.open(QIODevice::ReadOnly) || file.size() > 128*1024) return;
        QDataStream stream(&file); stream.setVersion(QDataStream::Qt_4_8);
        QList<QByteArray> rows; stream >> rows;
        if (stream.status() != QDataStream::Ok) return;
        QList<QNetworkCookie> cookies;
        for (int i=0;i<rows.size();++i) cookies += QNetworkCookie::parseCookies(rows.at(i));
        setAllCookies(cookies);
    }
    bool persist() {
        QFile file("data/session.cookies");
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
        file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
        QList<QByteArray> rows;
        const QList<QNetworkCookie> cookies=allCookies();
        for (int i=0;i<cookies.size();++i) rows << cookies.at(i).toRawForm();
        QDataStream stream(&file); stream.setVersion(QDataStream::Qt_4_8); stream << rows;
        return stream.status()==QDataStream::Ok && file.flush();
    }
    void clearSession() { setAllCookies(QList<QNetworkCookie>()); QFile::remove("data/session.cookies"); }
};
#endif
