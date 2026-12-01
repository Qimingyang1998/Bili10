#include "seekrepeater.h"

SeekRepeater::SeekRepeater(QObject *parent) : QObject(parent), m_direction(0)
{
    m_timer.setInterval(500);
    connect(&m_timer, SIGNAL(timeout()), this, SLOT(repeat()));
}
void SeekRepeater::press(int direction)
{
    if ((direction != -1 && direction != 1) || m_direction == direction) return;
    m_direction = direction; m_timer.start();
    emit step(direction * 15000);
}
void SeekRepeater::release(int direction)
{
    if (direction == m_direction) stop();
}
void SeekRepeater::stop() { m_timer.stop(); m_direction = 0; }
void SeekRepeater::repeat()
{
    if (m_direction) emit step(m_direction * 15000);
    else m_timer.stop();
}
