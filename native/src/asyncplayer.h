#ifndef BILI10_ASYNCPLAYER_H
#define BILI10_ASYNCPLAYER_H
#include <QObject>
#include <QThread>
#include <QMutex>
#include <QUrl>
#include <QSize>
#include <QVariantMap>

class PlaybackWorker : public QObject {
    Q_OBJECT
public:
    PlaybackWorker();
    // Called by the UI thread; only the latest command is retained.
    void enqueue(const QVariantMap &command);
signals:
    void snapshot(const QVariantMap &state);
    void failed(int code, uint epoch);
private slots:
    void apply();
    void publish();
    void nativeError();
private:
    bool check(int code);
    QMutex m_mutex;
    QVariantMap m_command;
    bool m_scheduled;
    QObject *m_native;
    uint m_epoch, m_seekSerial;
};

class AsyncPlayer : public QObject {
    Q_OBJECT
    Q_PROPERTY(QUrl sourceUrl READ sourceUrl WRITE setSourceUrl NOTIFY changed)
    Q_PROPERTY(QString windowId READ windowId WRITE setWindowId)
    Q_PROPERTY(QString windowGroupId READ windowGroupId WRITE setWindowGroupId)
    Q_PROPERTY(QVariant position READ position NOTIFY positionChanged)
    Q_PROPERTY(QVariant duration READ duration NOTIFY durationChanged)
    Q_PROPERTY(bool seekable READ seekable NOTIFY changed)
    Q_PROPERTY(QSize videoDimensions READ videoDimensions NOTIFY changed)
    Q_PROPERTY(int mediaState READ mediaState NOTIFY changed)
    Q_PROPERTY(int mediaError READ mediaError NOTIFY changed)
public:
    explicit AsyncPlayer(QObject *parent = 0);
    ~AsyncPlayer();
    QUrl sourceUrl() const { return m_url; }
    void setSourceUrl(const QUrl &url);
    QString windowId() const { return m_window; }
    void setWindowId(const QString &value);
    QString windowGroupId() const { return m_group; }
    void setWindowGroupId(const QString &value);
    QVariant position() const { return m_state.value("position", 0); }
    QVariant duration() const { return m_state.value("duration", 0); }
    bool seekable() const { return m_state.value("seekable").toBool(); }
    QSize videoDimensions() const { return m_state.value("dimensions").toSize(); }
    int mediaState() const;
    int mediaError() const { return m_error; }
    Q_INVOKABLE void play();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void reset();
    Q_INVOKABLE int seekTime(uint milliseconds);
signals:
    void changed();
    void positionChanged();
    void durationChanged();
    void error();
private slots:
    void receive(const QVariantMap &state);
    void receiveError(int code, uint epoch);
private:
    void submit();
    QThread m_thread;
    PlaybackWorker *m_worker;
    QUrl m_url;
    QString m_window, m_group;
    QVariantMap m_state;
    uint m_epoch, m_seekSerial, m_seekTarget;
    int m_mode, m_error;
};
#endif
