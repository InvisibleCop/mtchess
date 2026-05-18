#pragma once
#include <memory>
#include <mutex>
#include <map>
#include <set>
#include <boost/asio.hpp>
#include "../logic/game_server.hpp"

class Network_server {
private:
    struct Client_connection : private boost::asio::noncopyable {
        size_t id = -1;
        boost::asio::streambuf* buf_ptr;
        char output[256]{};
        size_t output_length{};
        boost::asio::ip::tcp::socket sock;
        boost::asio::steady_timer after_connection_timer;
        bool closed = false;
        explicit Client_connection(boost::asio::io_context& io);
        ~Client_connection();
        void close();
        [[nodiscard]] boost::asio::streambuf& get_buf() const;
    };
    std::mutex mtx;
    typedef std::shared_ptr<Client_connection> client_ptr;
    typedef std::shared_ptr<boost::asio::strand<boost::asio::io_context::executor_type>> strand_ptr;
    typedef boost::system::error_code error_code;
    boost::asio::io_context io;
    boost::asio::ip::tcp::acceptor acceptor;
    boost::asio::signal_set signals;
    size_t id_counter = 0;
    size_t num_threads = 1;
    bool logging = false; // thread unsafe, but it does not matter
    bool running = false;
    std::map<client_ptr, int> client_to_id{};
    std::map<int, client_ptr> id_to_client{};
    std::map<client_ptr, client_ptr> client_to_client{};
    std::map<client_ptr, strand_ptr> game_strands{};
    std::set<client_ptr> games{};
    boost::asio::steady_timer t;
    Game_server& game_server;
    boost::asio::strand<boost::asio::io_context::executor_type> connector_strand;
    boost::asio::executor_work_guard<boost::asio::io_context::executor_type> work;
    boost::asio::thread_pool pool;

    void start();
    void await_stop();
    void accept_connections();
    void handle_read(const client_ptr client);
    void handle_queuing_timeout(const client_ptr client);
    void handle_game_found(const client_ptr client);
    void handle_read_move(const client_ptr client);
    void handle_write_move(const client_ptr client);
    void handle_invalid_move(const client_ptr client);
    bool check_end(const client_ptr client, const std::string& status);
    void handle_close(const client_ptr client);
    void update_clocks();
    void handle_write_game_ended(const client_ptr client);
    void handle_player_disconnect(const client_ptr client);

public:
    Network_server(unsigned short port, size_t threads, bool log);
    ~Network_server();
    void run();
    void stop();
};
