#ifndef BILI10_FAKE_MEDIAPLAYER_H
#define BILI10_FAKE_MEDIAPLAYER_H
// Host-only blocking backend; the release build includes the actual BB10 SDK.
#include <QObject>
#include <QThread>
#include <QCoreApplication>
#include <QAtomicInt>
#include <QUrl>
#include <QSize>
namespace bb { namespace multimedia {
struct MediaState { enum Type { Unprepared, Prepared, Started, Paused, Stopped }; };
struct MediaError { enum Type { None, Failed }; };
struct VideoOutput { enum Type { PrimaryDisplay }; };
extern QAtomicInt livePlayers, peakPlayers, seekCalls, threadViolations;
inline void threadCheck() {
    if (QThread::currentThread() == QCoreApplication::instance()->thread()) threadViolations.ref();
}
class MediaPlayer : public QObject {
    Q_OBJECT
public:
    MediaPlayer(QObject *parent=0) : QObject(parent), m_state(MediaState::Unprepared), m_position(0) {
        threadCheck();livePlayers.ref();if(livePlayers.loadRelaxed()>peakPlayers.loadRelaxed())peakPlayers.storeRelaxed(livePlayers.loadRelaxed());
    }
    ~MediaPlayer() { threadCheck();livePlayers.deref(); }
    void setVideoOutput(VideoOutput::Type) { threadCheck(); }
    void setStatusInterval(unsigned int) { threadCheck(); }
    void setWindowId(const QString &) { threadCheck(); }
    void setWindowGroupId(const QString &) { threadCheck(); }
    void setSourceUrl(const QUrl &url) { threadCheck();m_url=url; }
    MediaState::Type mediaState() const { threadCheck();return m_state; }
    MediaError::Type mediaError() const { threadCheck();return MediaError::Failed; }
    unsigned int position() const { threadCheck();return m_position; }
    unsigned int duration() const { threadCheck();return m_state==MediaState::Unprepared?0:120000; }
    bool isSeekable() const { threadCheck();return m_state!=MediaState::Unprepared; }
    QSize videoDimensions() const { threadCheck();return QSize(1280,720); }
    MediaError::Type play() {
        threadCheck();QThread::msleep(180);
        if(m_url.path().contains("fail"))return MediaError::Failed;
        m_state=MediaState::Started;emit mediaStateChanged(m_state);return MediaError::None;
    }
    MediaError::Type pause() { threadCheck();m_state=MediaState::Paused;emit mediaStateChanged(m_state);return MediaError::None; }
    MediaError::Type reset() {
        threadCheck();QThread::msleep(120);m_state=MediaState::Unprepared;m_position=0;
        emit positionChanged(0);emit mediaStateChanged(m_state);return MediaError::None;
    }
    MediaError::Type seekTime(unsigned int value) {
        threadCheck();seekCalls.ref();QThread::msleep(80);m_position=value;emit positionChanged(value);return MediaError::None;
    }
signals:
    void positionChanged(unsigned int);
    void durationChanged(unsigned int);
    void seekableChanged(bool);
    void videoDimensionsChanged(const QSize &);
    void mediaStateChanged(bb::multimedia::MediaState::Type);
    void error(bb::multimedia::MediaError::Type,unsigned int);
private:
    MediaState::Type m_state;
    unsigned int m_position;
    QUrl m_url;
};
} }
#endif
