#include "mediasource.h"
#include <QCoreApplication>
#include <QTimer>
#include <iostream>
class Printer : public QObject {
    Q_OBJECT
public slots:
    void ready(const QString &url,uint) { std::cout<<url.toStdString()<<std::endl; }
    void failed(const QString &message,uint) { std::cerr<<message.toStdString()<<std::endl; }
};
int main(int argc,char **argv){
    QCoreApplication app(argc,argv);const QStringList args=app.arguments();if(args.size()!=5)return 2;
    MediaSource source(args.at(4));Printer printer;
    QObject::connect(&source,SIGNAL(ready(QString,uint)),&printer,SLOT(ready(QString,uint)));
    QObject::connect(&source,SIGNAL(failed(QString,uint)),&printer,SLOT(failed(QString,uint)));
    source.configure(QUrl(args.at(1)),args.at(2).toLongLong(),args.at(3),1);
    QTimer::singleShot(60000,&app,SLOT(quit()));return app.exec();
}
#include "media_fixture.moc"
