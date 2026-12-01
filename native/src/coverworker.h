#ifndef BILI10_COVERWORKER_H
#define BILI10_COVERWORKER_H
#include <QObject>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QSslConfiguration>
#include <QHash>
#include <QSet>
#include <QTimer>
struct CoverJob { QUrl original; QByteArray data; uint started; };
class CoverWorker : public QObject {
    Q_OBJECT
public:
    explicit CoverWorker(const QString &directory,QObject *parent=0);
public slots:
    void enqueue(const QUrl &url);
    void setPaused(bool paused);
    void discardQueue();
signals:
    void done(const QUrl &url,const QString &path);
private slots:
    void read();void finished();void expire();
private:
    void pump();void finishJob(QNetworkReply *reply);
    QString path(const QUrl &url) const;
    void trim();
    QString m_directory;
    QNetworkAccessManager *m_network;
    QTimer *m_tick;
    QSslConfiguration m_ssl;
    QList<QUrl> m_queue;
    QSet<QString> m_pending;
    QHash<QNetworkReply*,CoverJob> m_jobs;
    bool m_paused;
};
#endif
