#include "asyncplayer.h"
#include "fake_mediaplayer.h"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QTimer>
#include <functional>
#include <iostream>
namespace bb { namespace multimedia {
QAtomicInt livePlayers(0),peakPlayers(0),seekCalls(0),threadViolations(0);
} }
#define CHECK(expr) do { if (!(expr)) { std::cerr << "FAIL line " << __LINE__ << ": " << #expr << std::endl; return 1; } } while (0)
static bool until(const std::function<bool()> &condition) {
    QElapsedTimer elapsed;elapsed.start();
    while(!condition() && elapsed.elapsed()<5000){QCoreApplication::processEvents();QThread::msleep(1);}
    return condition();
}
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    int heartbeats=0,errors=0;QTimer heartbeat;
    QObject::connect(&heartbeat,&QTimer::timeout,[&](){++heartbeats;});heartbeat.start(5);
    {
        AsyncPlayer player;QObject::connect(&player,&AsyncPlayer::error,[&](){++errors;});
        for(int i=0;i<8;++i){
            const int before=heartbeats;QElapsedTimer latency;latency.start();
            player.reset();player.setSourceUrl(QUrl(QString("http://127.0.0.1/video%1.mp4").arg(i)));player.play();
            CHECK(latency.elapsed()<100);CHECK(until([&](){return player.seekable();}));
            CHECK(heartbeats>before+10);CHECK(bb::multimedia::livePlayers.loadRelaxed()==1);
        }
        const int before=heartbeats;
        for(uint i=0;i<1000;++i)CHECK(player.seekTime(1000+i)==0);
        CHECK(until([&](){return player.position().toUInt()==1999;}));
        CHECK(bb::multimedia::seekCalls.loadRelaxed()<=3);CHECK(heartbeats>before);
        // Replace an in-flight source; obsolete snapshots may not restore duration.
        player.setSourceUrl(QUrl("http://127.0.0.1/obsolete.mp4"));player.play();
        player.reset();CHECK(player.duration().toUInt()==0);
        QElapsedTimer delay;delay.start();while(delay.elapsed()<450){QCoreApplication::processEvents();QThread::msleep(1);}
        CHECK(player.duration().toUInt()==0 && player.sourceUrl().isEmpty());
        player.setSourceUrl(QUrl("http://127.0.0.1/fail.mp4"));player.play();
        CHECK(until([&](){return errors>0;}));CHECK(player.mediaError()==1);
        player.reset();CHECK(until([&](){return bb::multimedia::livePlayers.loadRelaxed()==0;}));
    }
    CHECK(bb::multimedia::livePlayers.loadRelaxed()==0);
    CHECK(bb::multimedia::peakPlayers.loadRelaxed()==1);
    CHECK(bb::multimedia::threadViolations.loadRelaxed()==0);
    std::cout<<"PASS 8 source changes, UI heartbeat during blocking backend, one live decoder, coalesced seeks, stale-state rejection, errors and release"<<std::endl;
    return 0;
}
