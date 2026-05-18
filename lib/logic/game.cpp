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
    const auto lag_ping_compensation = std::chrono::milliseconds(150);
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
                remaining_time_white += lag_ping_compensation;
            } else {
                remaining_time_black += increment_seconds;
                remaining_time_black += lag_ping_compensation;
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

std::string Game::get_board_oneline() {
    std::lock_guard<std::mutex> lock(mtx);
    return board.stringify_oneline();
}

long long int Game::get_remaining_time_milliseconds(bool white) {
    std::lock_guard<std::mutex> lock(mtx);
    auto remaining_time = remaining_time_black;
    if (white) {
        remaining_time = remaining_time_white;
    }
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(remaining_time);
    return ms.count();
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

void Game::if_disconnect(int player) {
    std::lock_guard<std::mutex> lock(mtx);
    if (internal_id_black == player) {
        status = Game_status::PLAYER_DISCONNECTED;
        outcome = 1;
    } else if (internal_id_white == player) {
        status = Game_status::PLAYER_DISCONNECTED;
        outcome = -1;
    } else {
        throw std::runtime_error("trying to disconnect unknown player");
    }
}


