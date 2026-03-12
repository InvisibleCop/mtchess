#include <iostream>
#include <future>
#include <mutex>
#include <queue>
#include "lib/game.hpp"

std::map<int, Game*> id_game_map;
std::vector<Game*> games;
std::queue<int> instant_queue;
std::queue<int> blitz_queue;
std::queue<int> rapid_queue;
std::queue<int> long_queue;
std::mutex mtx;

bool get_input() {
    std::string str;
    std::stringstream ss;
    int player;
    std::string move;
    std::string word;
    std::getline(std::cin, str);
    std::lock_guard<std::mutex> lock(mtx);
    ss << str;
    ss >> word;
    if (word == "find") {
        ss >> player;
        ss >> word;
        if (word == "instant") {
            if (!instant_queue.empty()) {
                int opponent = instant_queue.front();
                instant_queue.pop();
                Game* gp = new Game(opponent, player, 5, 0);
                games.push_back(gp);
                id_game_map[player] = gp;
                id_game_map[opponent] = gp;
                std::cout << "game found" << std::endl;
                std::cout << gp -> get_board() << std::endl;
            } else {
                instant_queue.push(player);
            }
        } else if (word == "blitz") {
            if (!blitz_queue.empty()) {
                int opponent = blitz_queue.front();
                blitz_queue.pop();
                Game* gp = new Game(opponent, player, 300, 2);
                games.push_back(gp);
                id_game_map[player] = gp;
                id_game_map[opponent] = gp;
                std::cout << "game found" << std::endl;
                std::cout << gp -> get_board() << std::endl;
            } else {
                blitz_queue.push(player);
            }
        } else if (word == "rapid") {
            if (!rapid_queue.empty()) {
                int opponent = rapid_queue.front();
                rapid_queue.pop();
                Game* gp = new Game(opponent, player, 600, 5);
                games.push_back(gp);
                id_game_map[player] = gp;
                id_game_map[opponent] = gp;
                std::cout << "game found" << std::endl;
                std::cout << gp -> get_board() << std::endl;
            } else {
                rapid_queue.push(player);
            }
        } else if (word == "long") {
            if (!long_queue.empty()) {
                int opponent = long_queue.front();
                long_queue.pop();
                Game* gp = new Game(opponent, player, 1800, 15);
                games.push_back(gp);
                id_game_map[player] = gp;
                id_game_map[opponent] = gp;
                std::cout << "game found" << std::endl;
                std::cout << gp -> get_board() << std::endl;
            } else {
                long_queue.push(player);
            }
        } else {
            std::cout << "no such game format" << std::endl;
        }
    } else if (word == "quit") {
        return false;
    } else if (word == "status") {
        ss >> player;
        Game* gp = id_game_map.at(player);
        Game_status st = gp -> get_status();
        int outcome = gp -> who_won();
        switch (st) {
            case Game_status::ONGOING:
                std::cout << "still going" << std::endl;
                break;
            case Game_status::RESIGN:
                if (outcome == 1) {
                    std::cout << "white won ";
                } else {
                    std::cout << "black won ";
                }
                std::cout << "by resignation" << std::endl;
                break;
            case Game_status::CHECKMATE:
                if (outcome == 1) {
                    std::cout << "white won ";
                } else {
                    std::cout << "black won ";
                }
                std::cout << "by checkmate" << std::endl;
                break;
            case Game_status::STALEMATE:
                std::cout << "draw by stalemate" << std::endl;
                break;
            case Game_status::FIFTY_MOVE_RULE:
                std::cout << "draw by 50 move rule" << std::endl;
                break;
            case Game_status::THREEFOLD_REPETITION:
                std::cout << "draw by threefold repetition" << std::endl;
                break;
            case Game_status::INSUFFICIENT_MATERIAL:
                std::cout << "draw by insufficient material" << std::endl;
                break;
            case Game_status::TIMEOUT:
                if (outcome == 1) {
                    std::cout << "white won ";
                } else {
                    std::cout << "black won ";
                }
                std::cout << "by timeout" << std::endl;
                break;
            case Game_status::TIMEOUT_VS_INSUFFICIENT_MATERIAL:
                std::cout << "draw by timeout against insufficient material" << std::endl;
                break;
            default:
                break;
        }
    } else {
        player = std::stoi(word);
        ss >> word;
        while (!ss.eof()) {
            move += word;
            move += " ";
            ss >> word;
        }
        move += word;
        Game* gp = id_game_map.at(player);
        bool valid = gp -> handle_input(player, move);
        if (valid) {
            std::cout << gp -> get_board() << std::endl;
        } else {
            std::cout << "move invalid (or game has already ended)" << std::endl;
        }
    }
    return true;
}

void update_clocks() {
    std::lock_guard<std::mutex> lock(mtx);
    std::queue<std::future<void>> clock_update_futures;
    for (auto gp : games) {
        if (gp -> get_status() == Game_status::ONGOING) {
            clock_update_futures.push(std::async(&Game::update_clock, gp));
        }

    }
    while (!clock_update_futures.empty()) {
        auto& clock_update_f = clock_update_futures.front();
        clock_update_f.wait();
        clock_update_futures.pop();
    }
}

int main() { // this is async interaction with stdio as a test for future network API integration.
    auto f = std::async(get_input);
    while (true) {
        std::future_status status = f.wait_for(std::chrono::duration(std::chrono::milliseconds(0)));
        if (status == std::future_status::ready) {
            bool to_continue = f.get();
            if (!to_continue) {
                for (auto gp : games) {
                    delete gp;
                }
                return 0;
            }
            f = std::async(get_input);
        }
        auto _ = std::async(update_clocks);
        _.wait();
    }
}
