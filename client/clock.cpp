#include "clock.hpp"
#include <QTime>
#include <QTimer>

Clock::Clock(QWidget* parent) : QLCDNumber(parent) {
    time = QTime(0, 0, 0);
    stopped = true;
    setDigitCount(7);
    thread = new QThread(this);
    auto* timer = new QTimer(nullptr);
    timer -> setInterval(50);
    timer -> moveToThread(thread);
    connect(timer, &QTimer::timeout, this, &Clock::advance);
    connect(thread, &QThread::started, timer, QOverload<>::of(&QTimer::start));
    show_time();
}

void Clock::advance() {
    if (!stopped) {
        time = time.addMSecs(-50);
        show_time();
    }
}

void Clock::set_time(int ms) {
    time = QTime(0, 0, 0, 0).addMSecs(ms);
}

void Clock::start() {
    stopped = false;
    thread -> start();
}

void Clock::stop() {
    stopped = true;
}

void Clock::resume() {
    stopped = false;
}

void Clock::show_time() {
    QString text = time.toString("mm:ss.zzz");
    QString cropped = text.first(7);
    display(cropped);
}



