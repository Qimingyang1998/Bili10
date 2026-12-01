#include "asyncplayer.h"
#include <QMutexLocker>
#ifdef BILI10_PLAYER_TESTING
#include "fake_mediaplayer.h"
#else
#include <bb/multimedia/MediaPlayer>
#endif
using bb::multimedia::MediaPlayer;

PlaybackWorker::PlaybackWorker() : m_scheduled(false), m_native(0), m_epoch(0), m_seekSerial(0) {}
void PlaybackWorker::enqueue(const QVariantMap &command)
{
    QMutexLocker lock(&m_mutex);
    m_command = command;
    if (!m_scheduled) {
        m_scheduled = true;
        QMetaObject::invokeMethod(this, "apply", Qt::QueuedConnection);
    }
}
bool PlaybackWorker::check(int code)
{
    if (!code) return true;
    emit failed(code, m_epoch); return false;
}
void PlaybackWorker::apply()
{
    QVariantMap command;
    { QMutexLocker lock(&m_mutex); command = m_command; m_scheduled = false; }
    const uint epoch = command.value("epoch").toUInt();
    const QUrl url = command.value("url").toUrl();
    MediaPlayer *player = static_cast<MediaPlayer*>(m_native);
    if (epoch != m_epoch) {
        // Both resource release and decoder preparation run off the UI thread.
        if (player) { player->reset(); delete player; m_native = 0; player = 0; }
        m_epoch = epoch; m_seekSerial = 0;
    }
    if (url.isEmpty()) return;
    if (!player) {
        player = new MediaPlayer(this); m_native = player;
        connect(player, SIGNAL(positionChanged(unsigned int)), this, SLOT(publish()));
        connect(player, SIGNAL(durationChanged(unsigned int)), this, SLOT(publish()));
        connect(player, SIGNAL(seekableChanged(bool)), this, SLOT(publish()));
        connect(player, SIGNAL(videoDimensionsChanged(QSize)), this, SLOT(publish()));
        connect(player, SIGNAL(mediaStateChanged(bb::multimedia::MediaState::Type)), this, SLOT(publish()));
        connect(player, SIGNAL(error(bb::multimedia::MediaError::Type,unsigned int)), this, SLOT(nativeError()));
        player->setVideoOutput(bb::multimedia::VideoOutput::PrimaryDisplay);
        player->setStatusInterval(1000);
        player->setWindowId(command.value("window").toString());
        player->setWindowGroupId(command.value("group").toString());
        player->setSourceUrl(url);
    }
    const int mode = command.value("mode").toInt();
    if (mode == 1 && player->mediaState() != bb::multimedia::MediaState::Started) {
        if (!check(player->play())) return;
    } else if (mode == 2 && player->mediaState() == bb::multimedia::MediaState::Started) {
        if (!check(player->pause())) return;
    }
    const uint serial = command.value("seekSerial").toUInt();
    if (serial != m_seekSerial) {
        m_seekSerial = serial;
        if (!check(player->seekTime(command.value("seekTarget").toUInt()))) return;
    }
    publish();
}
void PlaybackWorker::publish()
{
    MediaPlayer *player = static_cast<MediaPlayer*>(m_native);
    if (!player) return;
    QVariantMap state;
    state["epoch"] = m_epoch; state["position"] = player->position();
    state["duration"] = player->duration(); state["seekable"] = player->isSeekable();
    state["dimensions"] = player->videoDimensions(); state["state"] = int(player->mediaState());
    emit snapshot(state);
}
void PlaybackWorker::nativeError()
{
    MediaPlayer *player = static_cast<MediaPlayer*>(m_native);
    if (player) check(player->mediaError());
}

AsyncPlayer::AsyncPlayer(QObject *parent) : QObject(parent), m_worker(new PlaybackWorker),
    m_epoch(0), m_seekSerial(0), m_seekTarget(0), m_mode(0), m_error(0)
{
    qRegisterMetaType<QVariantMap>("QVariantMap");
    m_worker->moveToThread(&m_thread);
    connect(m_worker, SIGNAL(snapshot(QVariantMap)), this, SLOT(receive(QVariantMap)), Qt::QueuedConnection);
    connect(m_worker, SIGNAL(failed(int,uint)), this, SLOT(receiveError(int,uint)), Qt::QueuedConnection);
    connect(&m_thread, SIGNAL(finished()), m_worker, SLOT(deleteLater()));
    m_thread.start();
}
AsyncPlayer::~AsyncPlayer() { m_thread.quit(); m_thread.wait(); }
int AsyncPlayer::mediaState() const { return m_state.value("state", int(bb::multimedia::MediaState::Unprepared)).toInt(); }
void AsyncPlayer::setSourceUrl(const QUrl &url)
{
    if (url == m_url) return;
    m_url = url; ++m_epoch; m_seekSerial = 0; m_seekTarget = 0; m_mode = 0; m_error = 0;
    m_state.clear(); emit changed(); emit durationChanged(); emit positionChanged(); submit();
}
void AsyncPlayer::setWindowId(const QString &value) { m_window = value; if (!m_url.isEmpty()) submit(); }
void AsyncPlayer::setWindowGroupId(const QString &value) { m_group = value; if (!m_url.isEmpty()) submit(); }
void AsyncPlayer::submit()
{
    QVariantMap command;
    command["epoch"] = m_epoch; command["url"] = m_url; command["window"] = m_window; command["group"] = m_group;
    command["mode"] = m_mode; command["seekSerial"] = m_seekSerial; command["seekTarget"] = m_seekTarget;
    m_worker->enqueue(command);
}
void AsyncPlayer::play() { if (!m_url.isEmpty()) { m_mode = 1; submit(); } }
void AsyncPlayer::pause() { if (!m_url.isEmpty()) { m_mode = 2; submit(); } }
void AsyncPlayer::reset() { setSourceUrl(QUrl()); }
int AsyncPlayer::seekTime(uint milliseconds)
{
    if (m_url.isEmpty() || !seekable()) return -1;
    m_seekTarget = qMin(milliseconds, duration().toUInt()); ++m_seekSerial; submit(); return 0;
}
void AsyncPlayer::receive(const QVariantMap &state)
{
    if (state.value("epoch").toUInt() != m_epoch || m_url.isEmpty()) return;
    const QVariant oldPosition = position(), oldDuration = duration();
    m_state = state; emit changed();
    if (oldDuration != duration()) emit durationChanged();
    if (oldPosition != position()) emit positionChanged();
}
void AsyncPlayer::receiveError(int code, uint epoch)
{
    if (epoch != m_epoch || m_url.isEmpty()) return;
    m_error = code; emit changed(); emit error();
}
