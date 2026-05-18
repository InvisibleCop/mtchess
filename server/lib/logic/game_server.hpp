#pragma once
#include <future>
#include <mutex>
#include <queue>
#include "game.hpp"

class Game_server { // meyers' singleton
public:
    static Game_server& getInstance();
    Game_server(const Game_server&) = delete;
    void operator=(const Game_server&) = delete;

    std::string process_input(int player, const std::string& str);
    int find_game(int player, const std::string &format);
    void update_clocks();
    void terminate_game(int player);
    std::string get_status(int player);
    void if_disconnect(int player);

private:
    std::map<int, Game*> player_game_map;
    std::map<Game*, std::pair<int, int>> game_players_map;
    std::vector<Game*> games;
    std::queue<int> instant_queue;
    std::queue<int> blitz_queue;
    std::queue<int> rapid_queue;
    std::queue<int> long_queue;

    Game_server();
    ~Game_server();
};
