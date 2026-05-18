#include <QGridLayout>
#include <QObject>
#include <QDialogButtonBox>
#include <iostream>
#include <QMessageBox>
#include "chessboard.hpp"
#include "clock.hpp"

Chessboard::Chessboard(NetworkClient* c, QWidget* parent) : QWidget(parent) {
    client = c;
    setFocusPolicy(Qt::StrongFocus);
    layout = new QGridLayout(this);
    layout -> setSpacing(0);
    for (int i = 0; i < 7; ++i) {
        layout -> setRowMinimumHeight(i, 60);
    }
    for (int j = 0; j < 12; ++j) {
        layout -> setColumnMinimumWidth(j, 60);
    }
    piece_to_image.insert({'p', R"(..\img\black_pieces\pawn.png)"});
    piece_to_image.insert({'P', R"(..\img\white_pieces\pawn.png)"});
    piece_to_image.insert({'r', R"(..\img\black_pieces\rook.png)"});
    piece_to_image.insert({'R', R"(..\img\white_pieces\rook.png)"});
    piece_to_image.insert({'b', R"(..\img\black_pieces\bishop.png)"});
    piece_to_image.insert({'B', R"(..\img\white_pieces\bishop.png)"});
    piece_to_image.insert({'n', R"(..\img\black_pieces\knight.png)"});
    piece_to_image.insert({'N', R"(..\img\white_pieces\knight.png)"});
    piece_to_image.insert({'k', R"(..\img\black_pieces\king.png)"});
    piece_to_image.insert({'K', R"(..\img\white_pieces\king.png)"});
    piece_to_image.insert({'q', R"(..\img\black_pieces\queen.png)"});
    piece_to_image.insert({'Q', R"(..\img\white_pieces\queen.png)"});
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            labels[i * 8 + j] = new ClickableLabel(this);
            connect(labels[i * 8 + j], &ClickableLabel::clicked, [this, i, j] { tile_clicked(i * 8 + j); });
            labels[i * 8 + j] -> setFixedSize(60, 60);
            labels[i * 8 + j] -> setAutoFillBackground(true);
            layout -> addWidget(labels[i * 8 + j], i, j);
        }
    }
    connect(this, &Chessboard::tile_clicked, &Chessboard::handle_click);
    clock1 = new Clock();
    clock2 = new Clock();
    clock1 -> start();
    clock2 -> start();
    clock1 -> stop();
    clock2 -> stop();
    clock1 -> show_time();
    clock2 -> show_time();
    button = new QPushButton("Find game");
    layout -> addWidget(clock1, 0, 8, 2, 4);
    layout -> addWidget(clock2, 6, 8, 2, 4);
    layout -> addWidget(button, 3, 9, 2, 2);
    connect(button, &QPushButton::clicked, this, &Chessboard::handle_find_game_dialog);
    connect(this, &Chessboard::signal_draw, &Chessboard::draw);
    connect(this, &Chessboard::signal_set_player_time, &Chessboard::set_player_time);
    connect(this, &Chessboard::signal_set_opponent_time, &Chessboard::set_opponent_time);
    connect(this, &Chessboard::signal_flick_player_time, &Chessboard::flick_player_time);
    connect(this, &Chessboard::signal_flick_opponent_time, &Chessboard::flick_opponent_time);
    connect(this, &Chessboard::signal_end, &Chessboard::end);
    connect(this, &Chessboard::signal_change_blocks, &Chessboard::change_blocks);
    QString init = "................................................................";
    draw(init);
}

void Chessboard::handle_click(int id) {
    if (blocks != 0) {
        return;
    }

    previous_tile = current_tile;
    current_tile = id;
    if (previous_tile == -1) {
        labels[current_tile] -> setStyleSheet("QLabel { background-color: rgb(255, 0, 0); }");
    } else {
        if ((previous_tile / 8 + previous_tile % 8) % 2 == 0) {
            labels[previous_tile] -> setStyleSheet("QLabel { background-color: rgb(232, 220, 209); }");
        } else {
            labels[previous_tile] -> setStyleSheet("QLabel { background-color: rgb(194, 163, 119); }");
        }
        if (previous_tile != current_tile) {
            client -> make_move(previous_tile, current_tile);
        }
        previous_tile = -1;
        current_tile = -1;
    }
}

void Chessboard::draw(QString pieces_oneline) {
    std::string str = pieces_oneline.toStdString();
    previous_tile = -1;
    current_tile = -1;
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            if ((i + j) % 2 == 0) {
                labels[i * 8 + j] -> setStyleSheet("QLabel { background-color: rgb(232, 220, 209); }");
            } else {
                labels[i * 8 + j] -> setStyleSheet("QLabel { background-color: rgb(194, 163, 119); }");
            }
            auto pixmap = QPixmap(60, 60);
            if (pieces_oneline[i * 8 + j] != '.') {
                pixmap.load(QString(piece_to_image[str[i * 8 + j]]), "PNG");
            } else {
                pixmap.fill(QColor(0, 0, 0, 0));
            }
            labels[i * 8 + j] -> setPixmap(pixmap);
        }
    }
}

void Chessboard::handle_find_game_dialog() {
    QMessageBox msg_box(this);
    msg_box.setText(tr("Choose the format:"));
    QPushButton* button_blitz = msg_box.addButton(tr("Blitz"), QMessageBox::ActionRole);
    QPushButton* button_rapid = msg_box.addButton(tr("Rapid"), QMessageBox::ActionRole);
    QPushButton* button_long = msg_box.addButton(tr("Long"), QMessageBox::ActionRole);
    QPushButton* button_cancel = msg_box.addButton(QMessageBox::Cancel);

    msg_box.exec();

    if (msg_box.clickedButton() == button_blitz) {
        client -> set_gamemode(GameMode::BLITZ);
    } else if (msg_box.clickedButton() == button_rapid) {
        client -> set_gamemode(GameMode::RAPID);
    } else if (msg_box.clickedButton() == button_long) {
        client -> set_gamemode(GameMode::LONG);
    }
    if (msg_box.clickedButton() != button_cancel) {
        client -> run();
        disconnect(button, &QPushButton::clicked, this, &Chessboard::handle_find_game_dialog);
        button -> setText(tr("Resign"));
        connect(button, &QPushButton::clicked, this, &Chessboard::handle_resign);
    }
}

void Chessboard::handle_resign() {
    if (blocks != 0) {
        return;
    }

    QMessageBox msg_box(this);
    msg_box.setText(tr("Do you really want to resign?"));
    msg_box.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
    msg_box.setDefaultButton(QMessageBox::No);

    int ret = msg_box.exec();

    switch (ret) {
        case QMessageBox::Yes:
            client -> resign();
            break;
        case QMessageBox::No:
            break;
    }
}

void Chessboard::set_player_time(int ms) {
    clock2 -> set_time(ms);
    clock2 -> show_time();
}

void Chessboard::set_opponent_time(int ms) {
    clock1 -> set_time(ms);
    clock1 -> show_time();
}

void Chessboard::end(int won, QString reason) {
    blocks = 1;
    client -> stop();
    clock1 -> stop();
    clock2 -> stop();
    std::string end_text;
    if (won == 1) {
        end_text = "You won!";
    } else if (won == 0) {
        end_text = "Draw!";
    } else if (won == -1) {
        end_text = "You lost!";
    }
    QString message = "Reason: " + reason;
    QMessageBox msg_box(this);
    msg_box.setText(QString::fromStdString(end_text));
    msg_box.setInformativeText(message);

    msg_box.exec();

    QApplication::quit();
}

void Chessboard::change_blocks(int delta) {
    blocks += delta;
}

void Chessboard::flick_player_time() {
    if (clock2_running) {
        clock2 -> stop();
        clock2 -> show_time();
        clock2_running = false;
    } else {
        clock2 -> resume();
        clock2_running = true;
    }
}

void Chessboard::flick_opponent_time() {
    if (clock1_running) {
        clock1 -> stop();
        clock1 -> show_time();
        clock1_running = false;
    } else {
        clock1 -> resume();
        clock1_running = true;
    }
}

void Chessboard::customEvent(QEvent *event) {
    // Проверяем, наше ли это событие
    if (event -> type() == DrawEvent::Type) {
        DrawEvent* e = static_cast<DrawEvent*>(event);
        emit signal_draw(e -> pieces_oneline);
    } else if (event -> type() == SetPlayerTimeEvent::Type) {
        SetPlayerTimeEvent* e = static_cast<SetPlayerTimeEvent*>(event);
        emit signal_set_player_time(e -> ms);
    } else if (event -> type() == SetOpponentTimeEvent::Type) {
        SetOpponentTimeEvent* e = static_cast<SetOpponentTimeEvent*>(event);
        emit signal_set_opponent_time(e -> ms);
    } else if (event -> type() == FlickPlayerTimeEvent::Type) {
        emit signal_flick_player_time();
    } else if (event -> type() == FlickOpponentTimeEvent::Type) {
        emit signal_flick_opponent_time();
    } else if (event -> type() == EndEvent::Type) {
        EndEvent* e = static_cast<EndEvent*>(event);
        emit signal_end(e -> win, e -> reason);
    } else if (event -> type() == ChangeBlocksEvent::Type) {
        ChangeBlocksEvent* e = static_cast<ChangeBlocksEvent*>(event);
        emit signal_change_blocks(e -> delta);
    } else {
        QObject::customEvent(event);
    }
}


