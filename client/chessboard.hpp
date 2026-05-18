#pragma once
#include <QWidget>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QEvent>
#include <QDialogButtonBox>
#include "clickable_label.hpp"
#include "clock.hpp"
#include "network_client.hpp"

class NetworkClient;

class DrawEvent : public QEvent {
public:
    // Регистрируем уникальный тип
    static const QEvent::Type Type = static_cast<QEvent::Type>(1001);

    DrawEvent(const QString& pieces) : QEvent(Type), pieces_oneline(pieces) {}
    QString pieces_oneline;
};

class SetPlayerTimeEvent : public QEvent {
public:
    // Регистрируем уникальный тип
    static const QEvent::Type Type = static_cast<QEvent::Type>(1002);

    SetPlayerTimeEvent(const int ms) : QEvent(Type), ms(ms) {}
    int ms;
};

class SetOpponentTimeEvent : public QEvent {
public:
    // Регистрируем уникальный тип
    static const QEvent::Type Type = static_cast<QEvent::Type>(1003);

    SetOpponentTimeEvent(const int ms) : QEvent(Type), ms(ms) {}
    int ms;
};

class FlickPlayerTimeEvent : public QEvent {
public:
    // Регистрируем уникальный тип
    static const QEvent::Type Type = static_cast<QEvent::Type>(1004);

    FlickPlayerTimeEvent() : QEvent(Type) {}
};

class FlickOpponentTimeEvent : public QEvent {
public:
    // Регистрируем уникальный тип
    static const QEvent::Type Type = static_cast<QEvent::Type>(1005);

    FlickOpponentTimeEvent() : QEvent(Type) {}
};

class EndEvent : public QEvent {
public:
    // Регистрируем уникальный тип
    static const QEvent::Type Type = static_cast<QEvent::Type>(1006);

    EndEvent(const int win, const QString& reason) : QEvent(Type), win(win), reason(reason) {}
    int win;
    QString reason;
};

class ChangeBlocksEvent : public QEvent {
public:
    // Регистрируем уникальный тип
    static const QEvent::Type Type = static_cast<QEvent::Type>(1007);

    ChangeBlocksEvent(const int delta) : QEvent(Type), delta(delta) {}
    int delta;
};

class Chessboard : public QWidget {
    Q_OBJECT

public:
    explicit Chessboard(NetworkClient*, QWidget* parent = nullptr);

protected:
    void customEvent(QEvent* event) override;

signals:
    void tile_clicked(int);
    void signal_draw(QString);
    void signal_set_player_time(int);
    void signal_set_opponent_time(int);
    void signal_flick_player_time();
    void signal_flick_opponent_time();
    void signal_end(int, QString);
    void signal_change_blocks(int);

private slots:
    void handle_click(int);
    void handle_find_game_dialog();
    void handle_resign();
    void draw(QString);
    void set_player_time(int);
    void set_opponent_time(int);
    void flick_player_time();
    void flick_opponent_time();
    void end(int, QString);
    void change_blocks(int);

private:
    NetworkClient* client;
    QGridLayout* layout;
    ClickableLabel* labels[64]{};
    Clock* clock1;
    Clock* clock2;
    QPushButton* button;

    int current_tile = -1;
    int previous_tile = -1;
    std::map<char, const char*> piece_to_image;
    int blocks = 1;
    bool clock1_running = false;
    bool clock2_running = false;
};