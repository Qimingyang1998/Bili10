#include "seekrepeater.h"
#include <QCoreApplication>
#include <QEventLoop>
#include <QTimer>
#include <QList>
#include <iostream>
#define CHECK(expr) do { if (!(expr)) { std::cerr << "FAIL line " << __LINE__ << ": " << #expr << std::endl; return 1; } } while (0)
static void wait(int milliseconds)
{
    QEventLoop loop;
    QTimer::singleShot(milliseconds, &loop, SLOT(quit()));
    loop.exec();
}
int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    SeekRepeater repeater;
    QList<int> steps;
    QObject::connect(&repeater, &SeekRepeater::step, [&](int ms) { steps << ms; });
    repeater.press(0);CHECK(!repeater.held() && steps.isEmpty());
    repeater.press(1);CHECK(repeater.held() && steps.size() == 1 && steps.last() == 15000);
    for (int i = 0; i < 20; ++i) repeater.press(1);
    CHECK(steps.size() == 1); // OS repeats must not multiply the application's timer.
    wait(1150);CHECK(steps.size() >= 2);
    for (int i = 0; i < steps.size(); ++i) CHECK(steps.at(i) == 15000);
    repeater.release(1);CHECK(!repeater.held());
    int count = steps.size();wait(600);CHECK(steps.size() == count);
    repeater.press(-1);CHECK(steps.size() == count + 1 && steps.last() == -15000);
    repeater.release(1);CHECK(repeater.held()); // Another key's release must not stop the held key.
    repeater.press(1);CHECK(steps.last() == 15000);
    repeater.release(-1);CHECK(repeater.held());
    repeater.stop();CHECK(!repeater.held());
    count = steps.size();wait(600);CHECK(steps.size() == count);
    std::cout << "PASS tap, hold, exact 15-second steps, repeat deduplication, direction switch, release and cancellation" << std::endl;
    return 0;
}
