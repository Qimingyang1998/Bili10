#include "coverworker.h"
#include "biliapi.h"
#include <QtNetwork/QNetworkRequest>
#include <QtGui/QImage>
#include <QtGui/QImageReader>
#include <QBuffer>
#include <QDateTime>
#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>
CoverWorker::CoverWorker(const QString &directory,QObject *parent):QObject(parent),m_directory(directory),m_network(0),m_tick(0),m_ssl(QSslConfiguration::defaultConfiguration()),m_paused(false){}
void CoverWorker::setPaused(bool paused){m_paused=paused;if(!paused)pump();}
void CoverWorker::discardQueue(){m_queue.clear();const QList<QNetworkReply*> replies=m_jobs.keys();for(int i=0;i<replies.size();++i)finishJob(replies.at(i));m_pending.clear();}
QString CoverWorker::path(const QUrl &url)const{return m_directory+"/thumb-v2-"+QString(QCryptographicHash::hash(url.toEncoded(),QCryptographicHash::Sha1).toHex())+".jpg";}
void CoverWorker::enqueue(const QUrl &url){
    if(!BiliApi::mediaUrlAllowed(url) || !url.host().endsWith(".hdslb.com"))return;
    if(!m_network){m_network=new QNetworkAccessManager(this);m_tick=new QTimer(this);connect(m_tick,SIGNAL(timeout()),this,SLOT(expire()));m_tick->start(1000);QDir().mkpath(m_directory);trim();}
    const QString file=path(url);if(QFileInfo(file).size()>0){emit done(url,file);return;}
    if(m_pending.contains(url.toString()))return;
    while(m_queue.size()>=24)m_pending.remove(m_queue.takeLast().toString());
    m_pending.insert(url.toString());m_queue.prepend(url);pump();
}
void CoverWorker::pump(){
    if(m_paused)return;
    while(m_jobs.size()<2 && !m_queue.isEmpty()){
        const QUrl original=m_queue.takeFirst();QUrl thumbnail=original;
        thumbnail.setPath(original.path().section('@',0,0)+"@320w_180h_1c.jpg");
        QNetworkRequest req(thumbnail);req.setSslConfiguration(m_ssl);req.setRawHeader("User-Agent","Mozilla/5.0");
        req.setRawHeader("Referer","https://www.bilibili.com/");req.setRawHeader("Accept-Encoding","identity");
        QNetworkReply *reply=m_network->get(req);reply->setReadBufferSize(65536);
        CoverJob job;job.original=original;job.started=QDateTime::currentDateTime().toTime_t();m_jobs.insert(reply,job);
        connect(reply,SIGNAL(readyRead()),this,SLOT(read()));connect(reply,SIGNAL(finished()),this,SLOT(finished()));
    }
}
void CoverWorker::read(){
    QNetworkReply *reply=qobject_cast<QNetworkReply*>(sender());if(!m_jobs.contains(reply))return;
    CoverJob &job=m_jobs[reply];job.data+=reply->readAll();
    if(job.data.size()>1536*1024)finishJob(reply);
}
void CoverWorker::finished(){
    QNetworkReply *reply=qobject_cast<QNetworkReply*>(sender());if(!m_jobs.contains(reply))return;
    CoverJob job=m_jobs.value(reply);job.data+=reply->readAll();QString file;
    if(reply->error()==QNetworkReply::NoError && reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt()==200 && job.data.size()<=1536*1024){
        QBuffer buffer(&job.data);buffer.open(QIODevice::ReadOnly);QImageReader reader(&buffer);QSize size=reader.size();
        if(size.isValid() && size.width()<=4096 && size.height()<=4096 && qint64(size.width())*size.height()<=8000000){
            size.scale(320,180,Qt::KeepAspectRatio);reader.setScaledSize(size);const QImage image=reader.read();
            file=path(job.original);if(image.isNull() || !image.save(file,"JPEG",78))file.clear();
        }
    }
    emit done(job.original,file);finishJob(reply);if(!file.isEmpty())trim();
}
void CoverWorker::finishJob(QNetworkReply *reply){
    if(!m_jobs.contains(reply))return;m_pending.remove(m_jobs.value(reply).original.toString());m_jobs.remove(reply);
    disconnect(reply,0,this,0);reply->abort();reply->deleteLater();pump();
}
void CoverWorker::expire(){
    const QList<QNetworkReply*> replies=m_jobs.keys();const uint now=QDateTime::currentDateTime().toTime_t();
    for(int i=0;i<replies.size();++i)if(m_jobs.contains(replies.at(i)) && now-m_jobs.value(replies.at(i)).started>15)finishJob(replies.at(i));
}
void CoverWorker::trim(){
    const QFileInfoList files=QDir(m_directory).entryInfoList(QDir::Files,QDir::Time);qint64 bytes=0;
    for(int i=0;i<files.size();++i){bytes+=files.at(i).size();if(i>=160 || bytes>20LL*1024*1024)QFile::remove(files.at(i).absoluteFilePath());}
}
