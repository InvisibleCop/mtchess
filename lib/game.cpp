#include "game.hpp"

Game::Game(int id_white, int id_black, int increment_format_starting_seconds, int increment_format_increment_seconds) {
    internal_id_white = id_white;
    internal_id_black = id_black;
    starting_time_seconds = std::chrono::seconds(increment_format_starting_seconds);
    increment_seconds = std::chrono::seconds(increment_format_increment_seconds);
    status = Game_status::ONGOING;
    last_timestamp = std::chrono::steady_clock::now();
    remaining_time_white = starting_time_seconds;
    remaining_time_black = starting_time_seconds;
    outcome = 0;
}

bool Game::handle_input(int id_requester, const std::string& request) {
    std::lock_guard<std::mutex> lock(mtx);
    const auto smoothing = std::chrono::milliseconds(0);
    bool white_halfmove = board.white_halfmove();
    int current_player = white_halfmove ? internal_id_white : internal_id_black;
    bool to_return = false;
    if (id_requester == current_player && status == Game_status::ONGOING) {
        to_return = board.make_move(request);
        status = board.get_status();
        outcome = board.who_won();
        if (to_return) {
            if (white_halfmove) {
                remaining_time_white += increment_seconds;
                remaining_time_white += smoothing;
            } else {
                remaining_time_black += increment_seconds;
                remaining_time_black += smoothing;
            }
        }
    }
    return to_return;
}

Game_status Game::get_status() {
    std::lock_guard<std::mutex> lock(mtx);
    return status;
}

int Game::who_won() {
    std::lock_guard<std::mutex> lock(mtx);
    return outcome;
}

std::string Game::get_board() {
    std::lock_guard<std::mutex> lock(mtx);
    return board.stringify();
}

std::chrono::duration<double> Game::get_remaining_time(bool white) {
    std::lock_guard<std::mutex> lock(mtx);
    if (white) {
        return remaining_time_white;
    } else {
        return remaining_time_black;
    }
}

void Game::update_clock() {
    std::lock_guard<std::mutex> lock(mtx);
    const auto new_timestamp = std::chrono::steady_clock::now();
    const auto time_elapsed = new_timestamp - last_timestamp;
    bool white_halfmove = board.white_halfmove();
    if (white_halfmove) {
        remaining_time_white -= time_elapsed;
        if (remaining_time_white < std::chrono::duration<double>(0)) {
            if (board.count_material(false) == 0) {
                status = Game_status::TIMEOUT_VS_INSUFFICIENT_MATERIAL;
            } else {
                status = Game_status::TIMEOUT;
                outcome = -1;
            }
        }
    } else {
        remaining_time_black -= time_elapsed;
        if (remaining_time_black < std::chrono::duration<double>(0)) {
            if (board.count_material(true) == 0) {
                status = Game_status::TIMEOUT_VS_INSUFFICIENT_MATERIAL;
            } else {
                status = Game_status::TIMEOUT;
                outcome = 1;
            }
        }
    }
    last_timestamp = new_timestamp;
}


