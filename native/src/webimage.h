#ifndef BILI10_WEBIMAGE_H
#define BILI10_WEBIMAGE_H
#include <bb/cascades/ImageView>
#include <QPointer>
#include "coverworker.h"
class WebImage : public bb::cascades::ImageView {
    Q_OBJECT
    Q_PROPERTY(QUrl url READ url WRITE setUrl NOTIFY urlChanged)
public:
    explicit WebImage(bb::cascades::Container *parent=0);
    static void initialize(CoverWorker *worker) { s_worker=worker; }
    QUrl url() const { return m_url; }
    void setUrl(const QUrl &url);
signals:
    void urlChanged();
    void request(const QUrl &url);
private slots:
    void completed(const QUrl &url,const QString &path);
private:
    static CoverWorker *s_worker;
    QUrl m_url;
};
#endif
