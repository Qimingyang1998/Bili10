#ifndef BILI10_ACCOUNT_H
#define BILI10_ACCOUNT_H
#include <QObject>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QTimer>
#include "cookiejar.h"
class Account : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString summary READ summary NOTIFY changed)
    Q_PROPERTY(bool scanned READ scanned NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(QString name READ name NOTIFY changed)
    Q_PROPERTY(QString avatar READ avatar NOTIFY changed)
    Q_PROPERTY(QString mid READ mid NOTIFY changed)
    Q_PROPERTY(QString qrImage READ qrImage NOTIFY changed)
    Q_PROPERTY(bool loggedIn READ loggedIn NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
public:
    Account(QNetworkAccessManager *network, QObject *parent=0);
    QString summary() const { return m_summary; }
    bool scanned() const { return m_scanned; }
    Q_INVOKABLE void enterPage();
    Q_INVOKABLE void leavePage();
    QString status() const { return m_status; }
    QString name() const { return m_name; }
    QString avatar() const { return m_avatar; }
    QString mid() const { return m_mid; }
    QString qrImage() const { return m_qrImage; }
    bool loggedIn() const { return m_loggedIn; }
    bool busy() const { return m_reply!=0; }
    Q_INVOKABLE void login();
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void cancelLogin();
    Q_INVOKABLE void logout();
signals:
    void changed();
private slots:
    void finished();
    void readData();
    void poll();
    void timedOut();
private:
    enum Operation { User, Generate, Poll };
    void send(const QUrl &url, Operation op);
    void stopRequest();
    QNetworkAccessManager *m_network;
    QNetworkReply *m_reply;
    QTimer m_poll, m_timeout;
    QString m_avatar,m_status,m_name,m_key,m_qrImage,m_qrPath;
    QString m_mid;
    QByteArray m_body;
    QString m_summary;
    bool m_pageOpen, m_scanned, m_loggedIn;
    int m_sequence;
    uint m_expires;
    Operation m_operation;
};
#endif
