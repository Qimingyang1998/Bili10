#ifndef BILI10_SEEKREPEATER_H
#define BILI10_SEEKREPEATER_H
#include <QObject>
#include <QTimer>

class SeekRepeater : public QObject {
    Q_OBJECT
public:
    explicit SeekRepeater(QObject *parent = 0);
    void press(int direction);
    void release(int direction);
    bool held() const { return m_direction != 0; }
public slots:
    void stop();
signals:
    void step(int milliseconds);
private slots:
    void repeat();
private:
    QTimer m_timer;
    int m_direction;
};
#endif
