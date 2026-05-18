#include <iostream>
#include <set>
#include <boost/thread.hpp>
#include <boost/exception/diagnostic_information.hpp>
#include "network_server.hpp"

namespace basio = boost::asio;
namespace bip = boost::asio::ip;

Network_server::Client_connection::Client_connection(basio::io_context& io) :
    sock(io),
    after_connection_timer(io) {
    buf_ptr = new basio::streambuf(256);
}

void Network_server::Client_connection::close() {
    closed = true;
}

Network_server::Client_connection::~Client_connection() {
    //std::cout << "destroying " << id << std::endl;
    //std::cout << "~Client_connection() called" << std::endl;
    delete buf_ptr;
    //std::cout << "buf_ptr successfully destroyed" << std::endl;
    //std::cout.flush();
}

basio::streambuf& Network_server::Client_connection::get_buf() const {
    return *buf_ptr;
}

Network_server::Network_server(unsigned short port, size_t threads, bool log) :
    acceptor(io, bip::tcp::endpoint(bip::tcp::v4(), port)),
    connector_strand(basio::make_strand(io)),
    game_server(Game_server::getInstance()),
    t(io),
    signals(io),
    num_threads(threads),
    logging(log),
    pool(threads),
    work(boost::asio::make_work_guard(io))
    {
    signals.add(SIGINT);
    signals.add(SIGTERM);
    #if defined(SIGQUIT)
        signals.add(SIGQUIT);
    #endif // defined(SIGQUIT)

    await_stop();

    start();
}

void Network_server::run() {
    if (logging) {
        std::cout << "using " << num_threads << '/' << boost::thread::hardware_concurrency() << " threads" << std::endl;
    }

    running = true;
    boost::asio::post(pool,[this](){
        try {
            std::cout << "run" << std::endl;
            io.run();
        } catch (...) {
            std::cerr << boost::current_exception_diagnostic_information() << std::endl;
        }
    });

    pool.join();
}

void Network_server::stop() {
    std::cout << "stop" << std::endl;
    io.stop();
    pool.join();
    work.reset();
}

void Network_server::start() {
    accept_connections();
    update_clocks();
}

void Network_server::await_stop() {
    signals.async_wait(
            [this](boost::system::error_code /*ec*/, int signo)
            {
                std::cout << signo << std::endl;
                stop();
            });
}

void Network_server::accept_connections() {
    client_ptr new_client(new Client_connection(io));
    acceptor.async_accept(new_client -> sock, [this, new_client](error_code ec) {
        if (!ec) {
            if (logging) {
                std::cout << "connected from: " << new_client -> sock.remote_endpoint().address().to_string()
                          << ":" << new_client -> sock.remote_endpoint().port() << std::endl;
            }
            handle_read(new_client);
        } else {
            if (logging) {
                std::cerr << "connection failed" << '\n';
                std::cerr << ec.what() << '\n';
                std::cerr << ec.message() << '\n';
                std::cerr.flush();
            }
        }
        accept_connections();
    });
}

void Network_server::handle_read(const client_ptr client) {
    client -> after_connection_timer.expires_after(std::chrono::seconds(3));
    client -> after_connection_timer.async_wait([this, client](error_code ec) {
        if (!ec) {
            std::lock_guard<std::mutex> lock(mtx);
            if (client -> id == -1) {
                client -> close();
                if (logging) {
                    std::cout << "queuing timeout" << std::endl;
                }
                std::string ret = "queuing timeout\n";
                for (int _ = 0; _ < ret.length(); ++_) {
                    client -> output[_] = ret[_];
                }
                client -> output_length = ret.length();
                handle_queuing_timeout(client);
            }
        } else {
            if (logging) {
                std::cerr << "timer failed" << '\n';
                std::cerr << ec.what() << '\n';
                std::cerr << ec.message() << '\n';
                std::cerr.flush();
            }
        }
    });

    basio::async_read_until(client -> sock, client -> get_buf(), '\n', basio::bind_executor(connector_strand,
            [this, client](error_code ec, size_t length) {
        if (!ec) {
            std::lock_guard<std::mutex> lock(mtx);
            if (client -> closed) {
                return;
            }
            int player1 = id_counter;
            int player2 = -2;
            std::istream msg(&(client -> get_buf()));
            std::string line;
            std::getline(msg, line);
            std::string first_word, word;
            std::string rest;
            std::stringstream ss;
            ss << line;
            ss >> first_word;
            ss >> word;
            while (!ss.eof()) {
                rest += word;
                rest += " ";
                ss >> word;
            }
            rest += word;
            if (logging) {
                std::cout << line << std::endl;
            }
            if (first_word.find("find") == 0) {
                player2 = game_server.find_game(player1, rest);
                if (player2 == -2) {
                    boost::system::error_code ignored_ec;
                    client -> sock.shutdown(boost::asio::socket_base::shutdown_both, ignored_ec);
                    client -> sock.close(ignored_ec);
                } else if (player2 == -1) {
                    client -> id = player1;
                    client_to_id[client] = player1;
                    id_to_client[player1] = client;
                    ++id_counter;
                } else {
                    client_ptr opponent;
                    opponent = id_to_client[player2];
                    client -> id = player1;
                    client_to_id[client] = player1;
                    id_to_client[player1] = client;
                    ++id_counter;
                    client_to_client[client] = opponent;
                    client_to_client[opponent] = client;
                    std::string ret_white = "found: white\n";
                    std::string ret_black = "found: black\n";
                    for (int _ = 0; _ < ret_black.length(); ++_) {
                        client -> output[_] = ret_black[_];
                    }
                    client -> output_length = ret_black.length();
                    for (int _ = 0; _ < ret_white.length(); ++_) {
                        opponent -> output[_] = ret_white[_];
                    }
                    opponent -> output_length = ret_white.length();
                    basio::strand<basio::io_context::executor_type> game_strand(basio::make_strand(io));
                    auto game_strand_ptr {std::make_shared<basio::strand<basio::io_context::executor_type>>(game_strand)};
                    game_strands[client] = game_strand_ptr;
                    game_strands[opponent] = game_strand_ptr;
                    games.insert(client);
                    handle_game_found(client);
                    handle_game_found(opponent);
                }
            } else {
                boost::system::error_code ignored_ec;
                client -> sock.shutdown(boost::asio::socket_base::shutdown_both, ignored_ec);
                client -> sock.close(ignored_ec);
            }
        } else {
            if (logging) {
                std::cerr << "read after connection failed" << '\n';
                std::cerr << ec.what() << '\n';
                std::cerr << ec.message() << '\n';
                std::cerr.flush();
            }
            if (!client -> closed) {
                boost::system::error_code ignored_ec;
                client -> sock.shutdown(boost::asio::socket_base::shutdown_both, ignored_ec);
                client -> sock.close(ignored_ec);
            }
        }
    }));
}

void Network_server::handle_queuing_timeout(const client_ptr client) {
    basio::async_write(client -> sock, basio::buffer(client -> output, client -> output_length),
                       [this, client](error_code ec, size_t length) {
        if (!ec) {
            for (int _ = 0; _ < length; ++_) {
                client -> output[_] = client -> output[_ + client -> output_length - length];
            }
            client -> output[client -> output_length - length] = '\0';
            client -> output_length -= length;
            boost::system::error_code ignored_ec;
            client -> sock.shutdown(boost::asio::socket_base::shutdown_both, ignored_ec);
            client -> sock.close(ignored_ec);
            if (logging) {
                std::cout << "timeout" << std::endl;
            }
        } else {
            if (logging) {
                std::cerr << "writing failed" << '\n';
                std::cerr << client -> closed << ' ' << client -> id << '\n';
                for (int _ = 0; _ < client -> output_length; ++_) {
                    std::cerr << client -> output[_];
                }
                std::cerr << ec.what() << '\n';
                std::cerr << ec.message() << '\n';
                std::cerr.flush();
            }
            boost::system::error_code ignored_ec;
            client -> sock.shutdown(boost::asio::socket_base::shutdown_both, ignored_ec);
            client -> sock.close(ignored_ec);
            if (logging) {
                std::cout << "timeout" << std::endl;
            }
        }
    });
}

void Network_server::handle_game_found(const client_ptr client) {
    std::string msg = client -> output;
    if (msg.find("found: ") == 0) {
        basio::async_write(client -> sock, basio::buffer(client -> output, client -> output_length),
                           basio::bind_executor(connector_strand, [this, client](error_code ec, size_t length) {
            if (!ec) {
                for (int _ = 0; _ < length; ++_) {
                    client -> output[_] = client -> output[_ + client -> output_length - length];
                }
                client -> output[client -> output_length - length] = '\0';
                client -> output_length -= length;
                handle_read_move(client);
            } else {
                if (logging) {
                    std::cerr << "writing failed" << '\n';
                    std::cerr << ec.what() << '\n';
                    std::cerr << ec.message() << '\n';
                    std::cerr.flush();
                }
                game_server.if_disconnect(client -> id);
                handle_player_disconnect(client);
            }
        }));
    } else {
        throw std::runtime_error("unexpected message");
    }
}

void Network_server::handle_read_move(const client_ptr client) {
    strand_ptr strand = game_strands[client];
    basio::async_read_until(client -> sock, client -> get_buf(), '\n', basio::bind_executor(*strand,
            [this, client](error_code ec, size_t length) {
        if (client -> closed) {
            return;
        }
        if (!ec) {
            std::istream msg(&(client -> get_buf()));
            std::string line;
            std::getline(msg, line);
            std::string first_word, word;
            std::string rest;
            std::stringstream ss;
            ss << line;
            ss >> first_word;
            ss >> word;
            while (!ss.eof()) {
                rest += word;
                rest += " ";
                ss >> word;
            }
            rest += word;
            if (logging) {
                std::cout << line << std::endl;
            }
            std::string ret;
            if (first_word.find("move") == 0) {
                std::lock_guard<std::mutex> lock(mtx);
                ret = game_server.process_input(client -> id, rest);
                if (ret.find("valid:") == 0) {
                    client_ptr opponent = client_to_client[client];
                    for (int _ = 0; _ < ret.length(); ++_) {
                        client -> output[_] = ret[_];
                        opponent -> output[_] = ret[_];
                    }
                    client -> output_length = ret.length();
                    opponent -> output_length = ret.length();
                    strand_ptr strand = game_strands[client];
                    handle_write_move(client);
                    handle_write_move(opponent);
                    auto status = game_server.get_status(client -> id);
                    auto has_ended = check_end(client, status);
                    if (has_ended) {
                        for (int _ = 0; _ < status.length(); ++_) {
                            client -> output[_] = status[_];
                            opponent -> output[_] = status[_];
                        }
                        client -> output_length = status.length();
                        opponent -> output_length = status.length();
                        handle_write_game_ended(client);
                        handle_write_game_ended(opponent);
                    } else {
                        handle_read_move(client);
                    }
                } else {
                    ret = "invalid move\n";
                    for (int _ = 0; _ < ret.length(); ++_) {
                        client -> output[_] = ret[_];
                    }
                    client -> output_length = ret.length();
                    handle_invalid_move(client);
                    handle_read_move(client);
                }
            } else if (first_word == "!") {
                ret = game_server.process_input(client -> id, "!");
                if (ret.find("valid:") == 0) {
                    client_ptr opponent = client_to_client[client];
                    auto status = game_server.get_status(client -> id);
                    for (int _ = 0; _ < status.length(); ++_) {
                        client -> output[_] = status[_];
                        opponent -> output[_] = status[_];
                    }
                    client -> output_length = status.length();
                    opponent -> output_length = status.length();
                    handle_write_game_ended(client);
                    handle_write_game_ended(opponent);
                } else {
                    ret = "invalid move\n";
                    for (int _ = 0; _ < ret.length(); ++_) {
                        client -> output[_] = ret[_];
                    }
                    client -> output_length = ret.length();
                    handle_invalid_move(client);
                    handle_read_move(client);
                }
            } else {
                ret = "invalid move\n";
                for (int _ = 0; _ < ret.length(); ++_) {
                    client -> output[_] = ret[_];
                }
                client -> output_length = ret.length();
                handle_invalid_move(client);
                handle_read_move(client);
            }
        } else {
            if (logging) {
                std::cerr << "reading move failed" << '\n';
                std::cerr << ec.what() << '\n';
                std::cerr << ec.message() << '\n';
                std::cerr.flush();
            }
            game_server.if_disconnect(client -> id);
            handle_player_disconnect(client);
        }
    }));
}

void Network_server::handle_invalid_move(const client_ptr client) {
    basio::async_write(client -> sock, basio::buffer(client -> output, client -> output_length),
                       [this, client](error_code ec, size_t length) {
        if (!ec) {
            for (int _ = 0; _ < length; ++_) {
               client -> output[_] = client -> output[_ + client -> output_length - length];
            }
            client -> output[client -> output_length - length] = '\0';
            client -> output_length -= length;
        } else {
            if (logging) {
                std::cerr << "writing failed" << '\n';
                std::cerr << ec.what() << '\n';
                std::cerr << ec.message() << '\n';
                std::cerr.flush();
            }
            game_server.if_disconnect(client -> id);
            handle_player_disconnect(client);
        }
    });
}


void Network_server::handle_write_move(const client_ptr client) {
    basio::async_write(client -> sock, basio::buffer(client -> output, client -> output_length),
                       [this, client](error_code ec, size_t length) {
        if (!ec) {
            for (int _ = 0; _ < length; ++_) {
                client -> output[_] = client -> output[_ + client -> output_length - length];
            }
            client -> output[client -> output_length - length] = '\0';
            client -> output_length -= length;
        } else {
            if (logging) {
                std::cerr << "writing failed" << '\n';
                std::cerr << ec.what() << '\n';
                std::cerr << ec.message() << '\n';
                std::cerr.flush();
            }
            game_server.if_disconnect(client -> id);
            handle_player_disconnect(client);
        }
    });
}

bool Network_server::check_end(const client_ptr client, const std::string& status) {
    int player = client_to_id[client];
    if (status == "not started\n") {
        throw std::runtime_error("checking status of a game that did not start yet");
    } else {
        if (status.find("ongoing") != 0) {
            return true;
        } else {
            return false;
        }
    }
}

void Network_server::handle_close(const client_ptr client) {
    std::lock_guard<std::mutex> lock(mtx);
    if (logging) {
        std::cout << "handling closing" << std::endl;
    }
    auto opponent = client_to_client[client];
    if (opponent -> closed) {
        if (logging) {
            std::cout << "closing: " << client -> sock.remote_endpoint().address().to_string()
                      << ":" << client -> sock.remote_endpoint().port() << " with id " << client -> id << std::endl;
            std::cout << "closing: " << opponent -> sock.remote_endpoint().address().to_string()
                      << ":" << opponent -> sock.remote_endpoint().port() << " with id " << opponent -> id << std::endl;
        }
        client -> close();
        int player1 = client -> id;
        int player2 = opponent -> id;
        client_to_id.erase(client);
        id_to_client.erase(player1);
        client_to_client.erase(client);
        client_to_id.erase(opponent);
        id_to_client.erase(player2);
        client_to_client.erase(opponent);
        game_strands.erase(client);
        game_strands.erase(opponent);
        if (games.contains(client)) {
            games.erase(client);
        } else {
            games.erase(opponent);
        }
        game_server.terminate_game(player1);
        boost::system::error_code ignored_ec;
        client -> sock.shutdown(boost::asio::socket_base::shutdown_both, ignored_ec);
        client -> sock.close(ignored_ec);
        opponent -> sock.shutdown(basio::socket_base::shutdown_both, ignored_ec);
        opponent -> sock.close(ignored_ec);
    } else {
        client -> close();
    }
}

void Network_server::update_clocks() {
    std::lock_guard<std::mutex> lock(mtx);
    game_server.update_clocks();
    for (auto client: games) {
        strand_ptr strand = game_strands[client];
        basio::post(*strand, [this, client] (){
            if (client -> closed) {
                return;
            }
            auto status = game_server.get_status(client -> id);
            bool has_ended = check_end(client, status);
            if (has_ended) {
                auto opponent = client_to_client[client];
                for (int _ = 0; _ < status.length(); ++_) {
                    client -> output[_] = status[_];

                }
                client -> output_length = status.length();

                handle_write_game_ended(client);
                if (opponent -> closed) {
                    return;
                }
                for (int _ = 0; _ < status.length(); ++_) {
                    opponent -> output[_] = status[_];
                }
                opponent -> output_length = status.length();
                handle_write_game_ended(opponent);
            }
        });
    }
    t.expires_after(std::chrono::seconds(1));
    t.async_wait([this](error_code ec) {
        if (!ec) {
            update_clocks();
        } else {
            if (logging) {
                std::cerr << "timer failed" << '\n';
                std::cerr << ec.what() << '\n';
                std::cerr << ec.message() << '\n';
                std::cerr.flush();
            }
            update_clocks();
        }
    });
}

void Network_server::handle_write_game_ended(const client_ptr client) {
    basio::async_write(client -> sock, basio::buffer(client -> output, client -> output_length),
                       [this, client](error_code ec, size_t length) {
        if (!ec) {
            for (int _ = 0; _ < length; ++_) {
                client -> output[_] = client -> output[_ + client -> output_length - length];
            }
            client -> output[client -> output_length - length] = '\0';
            client -> output_length -= length;
            handle_close(client);
        } else {
            if (logging) {
                std::cerr << "writing failed" << '\n';
                std::cerr << client -> closed << ' ' << client -> id << '\n';
                for (int _ = 0; _ < client -> output_length; ++_) {
                    std::cerr << client -> output[_];
                }
                std::cerr << ec.what() << '\n';
                std::cerr << ec.message() << '\n';
                std::cerr.flush();
            }
            handle_close(client);
        }
    });
}

void Network_server::handle_player_disconnect(const client_ptr client) {
    auto status = game_server.get_status(client -> id);
    auto opponent = client_to_client[client];
    handle_close(client);
    if (!opponent -> closed) {
        if (logging) {
            std::cout << "writing game ended" << std::endl;
        }
        for (int _ = 0; _ < status.length(); ++_) {
            opponent -> output[_] = status[_];
        }
        opponent -> output_length = status.length();
        handle_write_game_ended(opponent);
    }
}

Network_server::~Network_server() {
    if (running) {
        stop();
    }
}







