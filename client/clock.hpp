#pragma once
#include <QWidget>
#include <QLCDNumber>
#include <QTime>
#include <QThread>

class Clock : public QLCDNumber
{
    Q_OBJECT

public:
    explicit Clock(QWidget *parent = nullptr);
    void set_time(int ms);
    void start();
    void stop();
    void resume();
    void show_time();

private slots:
    void advance();

private:
    QTime time;
    QThread* thread;
    bool stopped;
};
