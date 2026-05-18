#pragma once
#include <memory>
#include <mutex>
#include <map>
#include <boost/asio.hpp>
#include <chessboard.hpp>
#include <QApplication>

enum class GameMode {
    BLITZ,
    RAPID,
    LONG,
};

class Chessboard;

class NetworkClient {
private:
    void start();
    void connect_to_server(boost::asio::ip::tcp::resolver::results_type results);
    void handle_read();
    void handle_send_find_request();
    void handle_close();
    std::pair<char, char> convert(int);
    Chessboard* board_ui;
    boost::asio::io_context io;
    boost::asio::ip::tcp::socket sock;
    boost::asio::ip::tcp::resolver resolver;
    boost::asio::executor_work_guard<boost::asio::io_context::executor_type> work;
    boost::asio::thread_pool pool;
    boost::asio::streambuf buf;
    typedef const boost::system::error_code error_code;
    GameMode mode;
    bool is_white;
    bool can_move;

public:
    NetworkClient();
    void set_board(Chessboard*);
    void set_gamemode(GameMode m);
    void make_move(int, int);
    void resign();
    void run();
    void stop();
};
