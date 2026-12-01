#ifndef BILI10_MEDIASOURCE_H
#define BILI10_MEDIASOURCE_H
#include <QObject>
#include <QtNetwork/QTcpServer>
#include <QtNetwork/QTcpSocket>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QSslConfiguration>
#include <QPointer>
#include <QTimer>

class MediaSource;
class MediaConnection : public QObject {
    Q_OBJECT
public:
    MediaConnection(QTcpSocket *socket, MediaSource *source);
    ~MediaConnection();
private slots:
    void readRequest(); void pump(); void readBlock(); void blockFinished(); void timeout();
private:
    void reject(int status, const QByteArray &reason);
    void fetchBlock(const QUrl &url);
    void abortReply();
    MediaSource *m_source;
    QTcpSocket *m_socket;
    QPointer<QNetworkReply> m_reply;
    QTimer m_timer;
    QByteArray m_request, m_block, m_received;
    qint64 m_position, m_end, m_blockStart, m_blockEnd;
    bool m_started;
    int m_redirects;
};

class MediaSource : public QObject {
    Q_OBJECT
    friend class MediaConnection;
public:
    explicit MediaSource(const QString &cacheDirectory, QObject *parent=0);
public slots:
    void configure(const QUrl &url, qint64 size, const QString &key, uint serial);
    void stop();
signals:
    void ready(const QString &url, uint serial);
    void failed(const QString &error, uint serial);
private slots:
    void accept();
private:
    QString blockPath(qint64 start) const;
    void trimCache();
    QTcpServer *m_server;
    QNetworkAccessManager *m_network;
    QSslConfiguration m_ssl;
    QUrl m_origin;
    QString m_directory, m_key;
    QByteArray m_token;
    qint64 m_size;
    uint m_serial;
    QList<QPointer<MediaConnection> > m_connections;
};
#endif
