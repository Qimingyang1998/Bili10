#include "mediasource.h"
#include "biliapi.h"
#include <QtNetwork/QNetworkRequest>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryFile>
#include <QUuid>
#include <QCryptographicHash>
#include <QRegExp>

static const qint64 BlockSize=1024*1024;
static bool allowedOrigin(const QUrl &url) {
#ifdef BILI10_TESTING
    if(url.scheme()=="http" && url.host()=="127.0.0.1")return true;
#endif
    return BiliApi::mediaUrlAllowed(url);
}
MediaSource::MediaSource(const QString &directory,QObject *parent):QObject(parent),m_server(0),m_network(0),
    m_ssl(QSslConfiguration::defaultConfiguration()),m_directory(directory),m_size(0),m_serial(0) {}
void MediaSource::configure(const QUrl &url,qint64 size,const QString &key,uint serial) {
    stop();
    m_serial=serial;
    if(!allowedOrigin(url) || size<=0 || size>2LL*1024*1024*1024){emit failed(QString::fromUtf8("视频流地址或长度无效"),m_serial);return;}
    if(!m_server){m_server=new QTcpServer(this);connect(m_server,SIGNAL(newConnection()),this,SLOT(accept()));}
    if(!m_network)m_network=new QNetworkAccessManager(this);
    if(!m_server->isListening() && !m_server->listen(QHostAddress::LocalHost,0)){emit failed(QString::fromUtf8("无法建立手机内部视频缓冲通道"),m_serial);return;}
    QDir().mkpath(m_directory);m_origin=url;m_size=size;
    m_key=QString(QCryptographicHash::hash((key+"|"+QString::number(size)).toUtf8(),QCryptographicHash::Sha1).toHex());
    m_token=QUuid::createUuid().toString().remove('{').remove('}').remove('-').toLatin1();
    const QFileInfoList partials=QDir(m_directory).entryInfoList(QStringList()<<"partial-*",QDir::Files);
    for(int i=0;i<partials.size();++i)QFile::remove(partials.at(i).absoluteFilePath());
    trimCache();emit ready(QString("http://127.0.0.1:%1/%2/video.mp4").arg(m_server->serverPort()).arg(QString(m_token)),m_serial);
}
void MediaSource::stop(){
    const QList<QPointer<MediaConnection> > clients=m_connections;m_connections.clear();
    for(int i=0;i<clients.size();++i)if(clients.at(i))delete clients.at(i).data();
    m_token.clear();m_size=0;
}
void MediaSource::accept(){
    while(m_server->hasPendingConnections()){
        for(int i=m_connections.size()-1;i>=0;--i)if(!m_connections.at(i))m_connections.removeAt(i);
        if(m_connections.size()>=3){if(m_connections.first())delete m_connections.first().data();m_connections.removeFirst();}
        m_connections << new MediaConnection(m_server->nextPendingConnection(),this);
    }
}
QString MediaSource::blockPath(qint64 start)const{return m_directory+"/"+m_key+"-"+QString::number(start)+".blk";}
void MediaSource::trimCache(){
    const QFileInfoList files=QDir(m_directory).entryInfoList(QStringList()<<"*.blk",QDir::Files,QDir::Time);
    qint64 total=0;
    for(int i=0;i<files.size();++i){total+=files.at(i).size();if(total>128LL*1024*1024)QFile::remove(files.at(i).absoluteFilePath());}
}
MediaConnection::MediaConnection(QTcpSocket *socket,MediaSource *source):QObject(source),m_source(source),m_socket(socket),
    m_position(0),m_end(0),m_blockStart(0),m_blockEnd(0),m_started(false),m_redirects(0){
    socket->setParent(this);socket->setReadBufferSize(8192);m_timer.setSingleShot(true);
    connect(socket,SIGNAL(readyRead()),this,SLOT(readRequest()));
    connect(socket,SIGNAL(disconnected()),this,SLOT(deleteLater()));
    connect(socket,SIGNAL(bytesWritten(qint64)),this,SLOT(pump()));
    connect(&m_timer,SIGNAL(timeout()),this,SLOT(timeout()));m_timer.start(10000);
    if(socket->bytesAvailable())readRequest();
}
MediaConnection::~MediaConnection(){abortReply();}
void MediaConnection::abortReply(){if(m_reply){disconnect(m_reply,0,this,0);m_reply->abort();m_reply->deleteLater();m_reply=0;}}
void MediaConnection::reject(int status,const QByteArray &reason){
    m_socket->write("HTTP/1.1 "+QByteArray::number(status)+" "+reason+"\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");m_socket->disconnectFromHost();
}
void MediaConnection::readRequest(){
    if(m_started)return;m_request+=m_socket->readAll();
    if(m_request.size()>8192){reject(431,"Too Large");return;}
    if(!m_request.contains("\r\n\r\n"))return;
    m_started=true;m_timer.stop();const QList<QByteArray> lines=m_request.split('\n');
    const QList<QByteArray> first=lines.first().trimmed().split(' ');
    if(first.size()!=3 || (first.at(0)!="GET" && first.at(0)!="HEAD")){reject(405,"Method Not Allowed");return;}
    if(m_source->m_token.isEmpty() || first.at(1)!="/"+m_source->m_token+"/video.mp4"){reject(404,"Not Found");return;}
    QByteArray range;int count=0;
    for(int i=1;i<lines.size();++i)if(lines.at(i).toLower().startsWith("range:")){range=lines.at(i).mid(6).trimmed();++count;}
    if(count>1 || !BiliApi::byteRange(range,m_source->m_size,&m_position,&m_end)){
        m_socket->write("HTTP/1.1 416 Range Not Satisfiable\r\nContent-Range: bytes */"+QByteArray::number(m_source->m_size)+"\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");m_socket->disconnectFromHost();return;
    }
    QByteArray header=range.isEmpty()?"HTTP/1.1 200 OK\r\n":"HTTP/1.1 206 Partial Content\r\n";
    header+="Content-Type: video/mp4\r\nAccept-Ranges: bytes\r\nCache-Control: private, no-store\r\nConnection: close\r\nContent-Length: "+QByteArray::number(m_end-m_position+1)+"\r\n";
    if(!range.isEmpty())header+="Content-Range: bytes "+QByteArray::number(m_position)+"-"+QByteArray::number(m_end)+"/"+QByteArray::number(m_source->m_size)+"\r\n";
    m_socket->write(header+"\r\n");
    if(first.at(0)=="HEAD"){m_socket->disconnectFromHost();return;}pump();
}
void MediaConnection::pump(){
    if(!m_started || m_socket->state()!=QAbstractSocket::ConnectedState || m_source->m_size<=0)return;
    if(m_position>m_end){m_socket->disconnectFromHost();return;}
    if(m_socket->bytesToWrite()>128*1024 || m_reply)return;
    const qint64 start=(m_position/BlockSize)*BlockSize;
    if(m_block.isEmpty() || m_blockStart!=start){
        m_block.clear();m_blockStart=start;m_blockEnd=qMin(start+BlockSize-1,m_source->m_size-1);
        QFile file(m_source->blockPath(start));
        if(file.open(QIODevice::ReadOnly) && file.size()==m_blockEnd-start+1)m_block=file.readAll();
        if(m_block.isEmpty()){m_redirects=0;fetchBlock(m_source->m_origin);return;}
    }
    while(m_position<=m_end && m_position<=m_blockEnd && m_socket->bytesToWrite()<128*1024){
        const qint64 length=qMin(qint64(64*1024),qMin(m_end-m_position+1,m_blockEnd-m_position+1));
        const qint64 written=m_socket->write(m_block.constData()+int(m_position-m_blockStart),length);
        if(written<=0)return;m_position+=written;
    }
    if(m_position>m_end)m_socket->disconnectFromHost();
    else if(m_position>m_blockEnd){m_block.clear();QTimer::singleShot(0,this,SLOT(pump()));}
}
void MediaConnection::fetchBlock(const QUrl &url){
    abortReply();m_received.clear();QNetworkRequest request(url);request.setSslConfiguration(m_source->m_ssl);
    request.setRawHeader("User-Agent","Mozilla/5.0");request.setRawHeader("Referer","https://www.bilibili.com/");
    request.setRawHeader("Accept-Encoding","identity");
    request.setRawHeader("Range","bytes="+QByteArray::number(m_blockStart)+"-"+QByteArray::number(m_blockEnd));
    m_reply=m_source->m_network->get(request);m_reply->setReadBufferSize(128*1024);
    connect(m_reply,SIGNAL(readyRead()),this,SLOT(readBlock()));connect(m_reply,SIGNAL(finished()),this,SLOT(blockFinished()));m_timer.start(30000);
}
void MediaConnection::readBlock(){
    if(!m_reply)return;m_received+=m_reply->readAll();
    if(m_received.size()>m_blockEnd-m_blockStart+1){timeout();return;}m_timer.start(30000);
}
void MediaConnection::blockFinished(){
    if(!m_reply)return;readBlock();if(!m_reply)return;m_timer.stop();
    const int status=m_reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QVariant redirect=m_reply->attribute(QNetworkRequest::RedirectionTargetAttribute);
    if(status>=300 && status<400 && redirect.isValid()){
        const QUrl next=m_reply->url().resolved(redirect.toUrl());
        if(++m_redirects<=3 && allowedOrigin(next)){fetchBlock(next);return;}
    }
    const QByteArray expected="bytes "+QByteArray::number(m_blockStart)+"-"+QByteArray::number(m_blockEnd)+"/"+QByteArray::number(m_source->m_size);
    const bool valid=m_reply->error()==QNetworkReply::NoError && m_received.size()==m_blockEnd-m_blockStart+1 &&
        ((status==206 && m_reply->rawHeader("Content-Range").trimmed()==expected) || (status==200 && m_blockStart==0 && m_blockEnd+1==m_source->m_size));
    abortReply();
    if(!valid){emit m_source->failed(QString::fromUtf8("视频分段读取失败，请重试或使用完整缓存播放"),m_source->m_serial);m_socket->abort();return;}
    m_block=m_received;m_received.clear();
    QTemporaryFile temp(m_source->m_directory+"/partial-XXXXXX");
    if(temp.open() && temp.write(m_block)==m_block.size() && temp.flush()){
        temp.close();const QString path=m_source->blockPath(m_blockStart);
        if(!QFile::exists(path) && temp.rename(path))temp.setAutoRemove(false);
    }
    m_source->trimCache();pump();
}
void MediaConnection::timeout(){
    m_timer.stop();abortReply();emit m_source->failed(QString::fromUtf8("视频缓冲超时，请检查网络"),m_source->m_serial);m_socket->abort();
}
