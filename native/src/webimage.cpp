#include "webimage.h"
#include "biliapi.h"
CoverWorker *WebImage::s_worker=0;
WebImage::WebImage(bb::cascades::Container *parent):ImageView(parent) {
    if(s_worker){
        connect(this,SIGNAL(request(QUrl)),s_worker,SLOT(enqueue(QUrl)),Qt::QueuedConnection);
        connect(s_worker,SIGNAL(done(QUrl,QString)),this,SLOT(completed(QUrl,QString)),Qt::QueuedConnection);
    }
}
void WebImage::setUrl(const QUrl &url) {
    const QUrl secure=BiliApi::secureMediaUrl(url.toString());
    if(secure==m_url)return;m_url=secure;resetImageSource();emit urlChanged();
    if(!secure.isEmpty() && s_worker)emit request(secure);
}
void WebImage::completed(const QUrl &url,const QString &path) {
    if(url==m_url && !path.isEmpty())setImageSource(QUrl::fromLocalFile(path));
}
