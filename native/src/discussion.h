#pragma once
#include <bb/cascades/ArrayDataModel>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QTimer>
#include <QMap>
#include <QSet>

class Discussion : public QObject {
    Q_OBJECT
    Q_PROPERTY(bb::cascades::DataModel* rows READ rows NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(bool loading READ loading NOTIFY changed)
    Q_PROPERTY(bool hasMore READ hasMore NOTIFY changed)
    Q_PROPERTY(bool inThread READ inThread NOTIFY changed)
    Q_PROPERTY(bool latest READ latest NOTIFY changed)
    Q_PROPERTY(bool enabled READ enabled NOTIFY overlayChanged)
public:
    explicit Discussion(QNetworkAccessManager *network);
    ~Discussion();
    void setKey(const QString &value) { key = value; }
    void setVideo(const QString &value);
    void setPart(const QString &value);
    bb::cascades::DataModel *rows() { return inThread() ? &thread : &main; }
    QString status() const { return message; }
    bool loading() const { return comments != 0; }
    bool hasMore() const { return inThread() ? threadMore : mainMore; }
    bool inThread() const { return !root.isEmpty(); }
    bool latest() const { return byTime; }
    bool enabled() const { return show; }
    Q_INVOKABLE void clearVideo();
    Q_INVOKABLE void open(bool newest);
    Q_INVOKABLE void expand(const QString &id);
    Q_INVOKABLE void collapse();
    Q_INVOKABLE void more();
    Q_INVOKABLE void toggle();
    Q_INVOKABLE QString bullet(int second) const;
signals:
    void changed();
    void overlayChanged();
    void notice(const QString &text);
private slots:
    void finished();
    void limit();
    void commentsTimeout();
    void overlayTimeout();
private:
    void loadComments();
    void loadOverlay();
    void parseOverlay(const QByteArray &bytes);
    void parseComments(const QByteArray &bytes);
    void cancel(QNetworkReply *&reply);
    void request(const QUrl &url, bool overlay);
    QNetworkAccessManager *net;
    QNetworkReply *comments, *dm;
    QTimer commentTimer, dmTimer;
    bb::cascades::ArrayDataModel main, thread;
    QMap<int,QString> lines;
    QSet<QString> ids;
    QString aid,cid,key,root,offset,message;
    int page;
    bool show,byTime,mainMore,threadMore,gettingKey;
};
