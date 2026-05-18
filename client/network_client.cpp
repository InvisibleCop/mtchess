#include <iostream>
#include <set>
#include <boost/thread.hpp>
#include <boost/exception/diagnostic_information.hpp>
#include "network_client.hpp"
#include <QString>

namespace basio = boost::asio;
namespace bip = boost::asio::ip;


NetworkClient::NetworkClient() :
    sock(io),
    pool(1),
    resolver(io),
    work(basio::make_work_guard(io))
    {
}

void NetworkClient::set_gamemode(GameMode m) {
    mode = m;
}

void NetworkClient::start() {
    resolver.async_resolve("127.0.0.1", "17500", [this] (error_code ec, auto results) {
        if (!ec) {
            connect_to_server(results);
        }
    });
}

void NetworkClient::connect_to_server(bip::tcp::resolver::results_type results) {
    basio::async_connect(sock, results, [this] (error_code ec, const auto& endpoint) {
        if (!ec) {
            handle_send_find_request();
        }
    });
}

void NetworkClient::handle_send_find_request() {
    std::string request;
    switch (mode) {
        case GameMode::BLITZ:
            request = "find blitz\n";
            qApp -> postEvent(board_ui, new SetPlayerTimeEvent(300000));
            qApp -> postEvent(board_ui, new SetOpponentTimeEvent(300000));
            break;
        case GameMode::RAPID:
            request = "find rapid\n";
            qApp -> postEvent(board_ui, new SetPlayerTimeEvent(600000));
            qApp -> postEvent(board_ui, new SetOpponentTimeEvent(600000));
            break;
        case GameMode::LONG:
            request = "find long\n";
            qApp -> postEvent(board_ui, new SetPlayerTimeEvent(1800000));
            qApp -> postEvent(board_ui, new SetOpponentTimeEvent(1800000));
            break;
    }
    basio::async_write(sock, basio::buffer(request), [this] (boost::system::error_code ec, size_t result) {
        if (!ec) {
            handle_read();
        }
    });
}

void NetworkClient::handle_read() {
    basio::async_read_until(sock, buf, '\n', [this] (boost::system::error_code ec, size_t result) {
        std::istream msg(&buf);
        std::string line;
        std::getline(msg, line);
        std::stringstream ss;
        ss << line;
        line.erase(line.find_last_not_of(" \t\n\r\f\v") + 1);
        buf.consume(result);
        std::string word;
        ss >> word;
        if (word == "found:") {
            std::string color;
            ss >> color;
            std::string board = "rnbqkbnrpppppppp................................PPPPPPPPRNBQKBNR";
            if (color == "white") {
                is_white = true;
                can_move = true;
                qApp -> postEvent(board_ui, new FlickPlayerTimeEvent());
            } else if (color == "black") {
                std::reverse(board.begin(), board.end());
                is_white = false;
                can_move = false;
                qApp -> postEvent(board_ui, new FlickOpponentTimeEvent());
            }
            qApp -> postEvent(board_ui, new DrawEvent(QString::fromStdString(board)));
            if (is_white) {
                qApp -> postEvent(board_ui, new ChangeBlocksEvent(-1));
            }
            handle_read();
        } else if (word == "valid:") {
            can_move = !can_move;
            std::string move_word;
            std::string move;
            std::string move_part;
            ss >> move_word;
            if (move_word == "move:") {
                ss >> move_part;
                while (move_part != "board:") {
                    move += move_part;
                    ss >> move_part;
                }
            }
            std::string board_word = move_part;
            std::string board;
            if (board_word == "board:") {
                ss >> board;
                if (!is_white) {
                    std::reverse(board.begin(), board.end());
                }
                qApp -> postEvent(board_ui, new DrawEvent(QString::fromStdString(board)));
            }
            std::string white_time_word;
            std::string white_time;
            ss >> white_time_word;
            if (white_time_word == "white_time:") {
                ss >> white_time;
                int white_time_ms = std::stoi(white_time);
                if (white_time_ms < 0) {
                    white_time_ms = 0;
                }
                if (is_white) {
                    qApp -> postEvent(board_ui, new SetPlayerTimeEvent(white_time_ms));
                } else {
                    qApp -> postEvent(board_ui, new SetOpponentTimeEvent(white_time_ms));
                }
            }
            std::string black_time_word;
            std::string black_time;
            ss >> black_time_word;
            if (black_time_word == "black_time:") {
                ss >> black_time;
                int black_time_ms = std::stoi(black_time);
                if (black_time_ms < 0) {
                    black_time_ms = 0;
                }
                if (!is_white) {
                    qApp -> postEvent(board_ui, new SetPlayerTimeEvent(black_time_ms));
                } else {
                    qApp -> postEvent(board_ui, new SetOpponentTimeEvent(black_time_ms));
                }
            }
            qApp -> postEvent(board_ui, new ChangeBlocksEvent(-1));
            qApp -> postEvent(board_ui, new FlickPlayerTimeEvent());
            qApp -> postEvent(board_ui, new FlickOpponentTimeEvent());
            handle_read();
        } else if (word == "end:") {
            std::string outcome_word;
            std::string outcome;
            int player_won = 0;
            ss >> outcome_word;
            if (outcome_word == "outcome:") {
                ss >> outcome;
                int who_won = std::stoi(outcome);
                if (who_won == 1) {
                    if (is_white) {
                        player_won = 1;
                    } else {
                        player_won = -1;
                    }
                } else if (who_won == 0) {
                    player_won = 0;
                } else if (who_won == -1) {
                    if (is_white) {
                        player_won = -1;
                    } else {
                        player_won = 1;
                    }
                }
            }
            std::string reason_word;
            std::string reason;
            ss >> reason_word;
            if (reason_word == "reason:") {
                ss >> reason;
            }
            std::string white_time_word;
            std::string white_time;
            ss >> white_time_word;
            if (white_time_word == "white_time:") {
                ss >> white_time;
                int white_time_ms = std::stoi(white_time);
                if (white_time_ms < 0) {
                    white_time_ms = 0;
                }
                if (is_white) {
                    qApp -> postEvent(board_ui, new SetPlayerTimeEvent(white_time_ms));
                } else {
                    qApp -> postEvent(board_ui, new SetOpponentTimeEvent(white_time_ms));
                }
            }
            std::string black_time_word;
            std::string black_time;
            ss >> black_time_word;
            if (black_time_word == "black_time:") {
                ss >> black_time;
                int black_time_ms = std::stoi(black_time);
                if (black_time_ms < 0) {
                    black_time_ms = 0;
                }
                if (!is_white) {
                    qApp -> postEvent(board_ui, new SetPlayerTimeEvent(black_time_ms));
                } else {
                    qApp -> postEvent(board_ui, new SetOpponentTimeEvent(black_time_ms));
                }
            }
            handle_close();
            qApp -> postEvent(board_ui, new EndEvent(player_won, QString::fromStdString(reason)));
        } else if (word == "invalid") {
            qApp -> postEvent(board_ui, new ChangeBlocksEvent(-2));
            handle_read();
        }
    });
}

void NetworkClient::run() {
    start();
    boost::asio::post(pool,[this](){
        try {
            io.run();
        } catch (...) {
            std::cerr << boost::current_exception_diagnostic_information() << std::endl;
        }
    });
}

void NetworkClient::stop() {
    io.stop();
    pool.join();
    work.reset();
}

void NetworkClient::handle_close() {
    boost::system::error_code ignored_ec;
    sock.shutdown(boost::asio::socket_base::shutdown_both, ignored_ec);
    sock.close(ignored_ec);
}

void NetworkClient::make_move(int from, int to) {
    if (!can_move) {
        return;
    }
    qApp -> postEvent(board_ui, new ChangeBlocksEvent(2));
    std::string request;
    if (!is_white) {
        from = 63 - from;
        to = 63 - to;
    }
    char from_row, from_col, to_row, to_col;
    auto p_from = convert(from);
    from_row = p_from.first;
    from_col = p_from.second;
    auto p_to = convert(to);
    to_row = p_to.first;
    to_col = p_to.second;
    request += "move ";
    request += from_row;
    request += from_col;
    request += ' ';
    request += to_row;
    request += to_col;
    request += '\n';
    basio::async_write(sock, basio::buffer(request), [] (boost::system::error_code ec, size_t result) {});
}

std::pair<char, char> NetworkClient::convert(int tile) {
    int row = tile / 8;
    int col = tile % 8;
    char first, second;
    switch (col) {
        case 0:
            first = 'a';
            break;
        case 1:
            first = 'b';
            break;
        case 2:
            first = 'c';
            break;
        case 3:
            first = 'd';
            break;
        case 4:
            first = 'e';
            break;
        case 5:
            first = 'f';
            break;
        case 6:
            first = 'g';
            break;
        case 7:
            first = 'h';
            break;
    }
    switch (row) {
        case 0:
            second = '8';
            break;
        case 1:
            second = '7';
            break;
        case 2:
            second = '6';
            break;
        case 3:
            second = '5';
            break;
        case 4:
            second = '4';
            break;
        case 5:
            second = '3';
            break;
        case 6:
            second = '2';
            break;
        case 7:
            second = '1';
            break;
    }
    return std::pair<char, char>({first, second});
}

void NetworkClient::resign() {
    if (can_move) {
        basio::async_write(sock, basio::buffer("!\n"), [] (boost::system::error_code ec, size_t result) {});
    }
}

void NetworkClient::set_board(Chessboard* board) {
    board_ui = board;
}

