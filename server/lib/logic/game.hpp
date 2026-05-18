#pragma once
#include "board.hpp"
#include <chrono>
#include <mutex>

class Game {
private:
    Board board;
    int internal_id_white;
    int internal_id_black;
    std::chrono::duration<double> starting_time_seconds{};
    std::chrono::duration<double> increment_seconds{};
    std::chrono::time_point<std::chrono::steady_clock> last_timestamp;
    std::chrono::duration<double> remaining_time_white{};
    std::chrono::duration<double> remaining_time_black{};
    Game_status status;
    int outcome;
    std::mutex mtx;

public:
    Game(int id_white, int id_black, int increment_format_starting_seconds, int increment_format_increment_seconds);
    bool handle_input(int id_requester, const std::string& request);
    Game_status get_status();
    [[nodiscard]] int who_won();
    std::string get_board();
    std::string get_board_oneline();
    long long int get_remaining_time_milliseconds(bool white);
    void update_clock();
    void if_disconnect(int player);
};
