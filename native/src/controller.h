#ifndef BILI10_CONTROLLER_H
#define BILI10_CONTROLLER_H
#include <QObject>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QSslError>
#include <QSettings>
#include <QTemporaryFile>
#include <QTimer>
#include <QUrl>
#include <QVariantList>
#include <QStringList>
#include <QPointer>
#include <bb/cascades/NavigationPane>
#include <bb/cascades/Page>
#include <bb/cascades/ArrayDataModel>
#include <bb/cascades/KeyEvent>
#include <QThread>
#include "mediasource.h"
#include "coverworker.h"
#include "seekrepeater.h"
#include "discussion.h"
class Controller : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString title READ title NOTIFY changed)
    Q_PROPERTY(QString author READ author NOTIFY changed)
    Q_PROPERTY(QString cover READ cover NOTIFY changed)
    Q_PROPERTY(QString description READ description NOTIFY changed)
    Q_PROPERTY(QString mediaUrl READ mediaUrl NOTIFY mediaReady)
    Q_PROPERTY(QStringList partTitles READ partTitles NOTIFY changed)
    Q_PROPERTY(QVariantList videos READ videos NOTIFY listChanged)
    Q_PROPERTY(QString listTitle READ listTitle NOTIFY listChanged)
    Q_PROPERTY(int downloadProgress READ downloadProgress NOTIFY changed)
    Q_PROPERTY(bb::cascades::DataModel* videosModel READ videosModel CONSTANT)
    Q_PROPERTY(bool hasMore READ hasMore NOTIFY changed)
    Q_PROPERTY(int feedIndex READ feedIndex NOTIFY changed)
    Q_PROPERTY(int itemCount READ itemCount NOTIFY changed)
public:
    explicit Controller(QObject *parent = 0, bool passport = false);
    ~Controller();
    QString status() const { return m_status; }
    bool busy() const { return m_reply != 0 || m_waitingStream; }
    bb::cascades::DataModel *videosModel() { return &m_model; }
    bool hasMore() const { return m_hasMore; }
    int feedIndex() const { return m_feedIndex; }
    int itemCount() const { return m_videos.size(); }
    CoverWorker *coverWorker() const { return m_coverWorker; }
    Q_INVOKABLE void selectFeed(int index);
    Q_INVOKABLE void more();
    Q_INVOKABLE void accountFeed(int index);
    Q_INVOKABLE void showHistory();
    Q_INVOKABLE void showRecent();
    Q_INVOKABLE void cloudHistory(bool more = false);
    Q_INVOKABLE void stopMedia();
    Q_INVOKABLE void stopSeekHold() { m_seekRepeater.stop(); }
    QString title() const { return m_title; }
    QString author() const { return m_author; }
    QString cover() const { return m_cover; }
    QNetworkAccessManager *network() { return &m_network; }
    void setAccount(QObject *account);
    void setNavigation(bb::cascades::NavigationPane *navigation);
    Q_INVOKABLE void openAccount();
    Q_INVOKABLE void reportUiError(const QString &message);
    QString description() const { return m_description; }
    QString mediaUrl() const { return m_media; }
    QString listTitle() const { return m_listTitle; }
    QStringList partTitles() const;
    QVariantList videos() const { return m_videos; }
    int downloadProgress() const { return m_progress; }
    Q_INVOKABLE void popular(bool more = false);
    Q_INVOKABLE void recommendations(bool more = false);
    Q_INVOKABLE void search(const QString &text, bool more = false);
    Q_INVOKABLE void history();
    Q_INVOKABLE void dynamics(bool more = false);
    Q_INVOKABLE void favorites(bool more = false);
    Q_INVOKABLE void load(const QString &text);
    Q_INVOKABLE void playPart(int index, int quality = 16, bool downloadFirst = false);
    Q_INVOKABLE void cancel();
    Q_INVOKABLE bool compactGrid() const { return m_settings.value("compactGrid", false).toBool(); }
    Q_INVOKABLE void saveGrid(bool compact) { m_settings.setValue("compactGrid", compact); }
    Q_INVOKABLE void back();
    Q_INVOKABLE void showKeys() { stopSeekHold(); emit keysRequested(); }
    Q_INVOKABLE void refreshList();
signals:
    void keysRequested();
    void homeVisible();
    void changed();
    void listChanged();
    void videoReady();
    void mediaReady();
    void qualityResolved(int requested, int actual, QVariantList formats, QVariantList accepted);
    void configureStream(const QUrl &url, qint64 size, const QString &key, uint serial);
    void stopStream();
    void pauseCovers(bool paused);
    void discardCovers();
    void seekStep(int milliseconds);
private slots:
    void videoKeyEvent(bb::cascades::KeyEvent *event);
    void accountChanged();
    void openVideoPage();
    void pagePopped(bb::cascades::Page *page);
    void pagePushed(bb::cascades::Page *page);
    void streamReady(const QString &url, uint serial);
    void streamFailed(const QString &error, uint serial);
    void finished();
    void timedOut();
    void downloadData();
    void downloadProgressed(qint64 received, qint64 total);
    void tlsErrors(const QList<QSslError> &errors);
private:
    bb::cascades::Page *createPage(const QString &file);
    QPointer<bb::cascades::NavigationPane> m_navigation;
    QPointer<bb::cascades::Page> m_videoPage, m_accountPage;
    enum Operation { None, Popular, Search, Details, PlayUrl, Nav, Download, Dynamics, FavoriteFolders, FavoriteItems, CloudHistory, Recommendations };
    void publish(const QVariantList &items, bool append, bool hasMore);
    void begin(Operation op);
    void send(const QUrl &url, Operation op, int redirects = 0);
    void sendApi();
    void fail(const QString &message);
    void abortRequest();
    void resetDownload();
    void download(const QUrl &url);
    void remember(const QVariantMap &video);
    void trimCache();
    const bool m_passport;
    QNetworkAccessManager m_network;
    Discussion m_discussion;
    bb::cascades::ArrayDataModel m_model;
    SeekRepeater m_seekRepeater;
    QThread m_streamThread, m_coverThread;
    MediaSource *m_streamWorker;
    CoverWorker *m_coverWorker;
    uint m_streamSerial;
    bool m_waitingStream, m_downloadFirst, m_hasMore;
    int m_feedIndex;
    QString m_historyMax, m_historyTime;
    QString m_lastAccountMid, m_recommendAccount, m_recommendShown;
    int m_recommendFreshIndex;
    bool m_recommendReloadPending;
    QNetworkReply *m_reply;
    QTimer m_timeout;
    QSettings m_settings;
    QTemporaryFile *m_file;
    Operation m_operation, m_pending;
    QUrl m_requestUrl;
    QObject *m_account;
    QString m_cover;
    QString m_offset, m_favoriteId, m_favoriteTitle;
    QByteArray m_body;
    QString m_bvid, m_status, m_title, m_author, m_description, m_media;
    QString m_key, m_keyword, m_listTitle, m_cachePath;
    QString m_tlsDetail;
    QVariantList m_parts, m_videos, m_recent;
    qint64 m_keyTime, m_downloaded;
    int m_part, m_quality, m_page, m_loadedPage, m_progress, m_redirects;
    bool m_append;
    bool m_updatingModel;
    bool m_autoPlayPending;
    bool m_tlsReady;
    Operation m_listOperation;
};
#endif
