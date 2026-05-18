#include "game_server.hpp"

Game_server& Game_server::getInstance() {
    static Game_server instance;
    return instance;
}

Game_server::Game_server() = default;

Game_server::~Game_server() {
    for (Game* gp : games) {
        delete gp;
    }
}

int Game_server::find_game(int player, const std::string& format) {
    if (format == "instant") {
        if (!instant_queue.empty()) {
            int opponent = instant_queue.front();
            instant_queue.pop();
            Game* gp = new Game(opponent, player, 5, 0);
            games.push_back(gp);
            player_game_map[player] = gp;
            player_game_map[opponent] = gp;
            game_players_map[gp] = {player, opponent};
            return opponent;
        } else {
            instant_queue.push(player);
            return -1;
        }
    } else if (format == "blitz") {
        if (!blitz_queue.empty()) {
            int opponent = blitz_queue.front();
            blitz_queue.pop();
            Game* gp = new Game(opponent, player, 300, 2);
            games.push_back(gp);
            player_game_map[player] = gp;
            player_game_map[opponent] = gp;
            game_players_map[gp] = {player, opponent};
            return opponent;
        } else {
            blitz_queue.push(player);
            return -1;
        }
    } else if (format == "rapid") {
        if (!rapid_queue.empty()) {
            int opponent = rapid_queue.front();
            rapid_queue.pop();
            Game* gp = new Game(opponent, player, 600, 5);
            games.push_back(gp);
            player_game_map[player] = gp;
            player_game_map[opponent] = gp;
            game_players_map[gp] = {player, opponent};
            return opponent;
        } else {
            rapid_queue.push(player);
            return -1;
        }
    } else if (format == "long") {
        if (!long_queue.empty()) {
            int opponent = long_queue.front();
            long_queue.pop();
            Game* gp = new Game(opponent, player, 1800, 15);
            games.push_back(gp);
            player_game_map[player] = gp;
            player_game_map[opponent] = gp;
            game_players_map[gp] = {player, opponent};
            return opponent;
        } else {
            long_queue.push(player);
            return -1;
        }
    } else {
        return -2;
    }
}

std::string Game_server::process_input(int player, const std::string& str) {
    std::string to_return;
    std::stringstream ss;
    std::string move;
    std::string word;
    // std::lock_guard<std::mutex> lock(mtx);
    ss << str;
    ss >> word;
    while (!ss.eof()) {
        move += word;
        move += " ";
        ss >> word;
    }
    move += word;
    Game* gp = player_game_map.at(player);
    bool valid = gp -> handle_input(player, move);
    if (valid) {
        to_return += "valid: ";
        to_return += "move: ";
        to_return += move;
        to_return += " board: ";
        to_return += gp -> get_board_oneline();
        to_return += " white_time: ";
        to_return += std::to_string(gp -> get_remaining_time_milliseconds(true));
        to_return += " black_time: ";
        to_return += std::to_string(gp -> get_remaining_time_milliseconds(false));
        to_return += "\n";
    } else {
        to_return += "invalid: move invalid or game has already ended\n";
    }
    return to_return;
}

void Game_server::update_clocks() {
    // std::lock_guard<std::mutex> lock(mtx);
    std::queue<std::future<void>> clock_update_futures;
    for (auto gp : games) {
        if (gp -> get_status() == Game_status::ONGOING) {
            clock_update_futures.push(std::async(std::launch::async, &Game::update_clock, gp));
        }
    }
    while (!clock_update_futures.empty()) {
        auto& clock_update_f = clock_update_futures.front();
        clock_update_f.wait();
        clock_update_futures.pop();
    }
}

void Game_server::terminate_game(int player) {
    Game* gp = player_game_map.at(player);
    auto players = game_players_map.at(gp);
    int player1 = players.first;
    int player2 = players.second;
    player_game_map.erase(player);
    if ((player == player1 && !player_game_map.contains(player2)) ||
    (player == player2 && !player_game_map.contains(player1))) {
        game_players_map.erase(gp);
        for (auto it = games.begin(); it != games.end(); ++it) {
            if (*it == gp) {
                games.erase(it);
                break;
            }
        }
        delete gp;
    }
}

std::string Game_server::get_status(int player) {
    try {
        Game* gp = player_game_map.at(player);
        Game_status status = gp -> get_status();
        int winner = gp -> who_won();
        std::string to_return = "end: ";
        switch (winner) {
            case -1:
                to_return += "outcome: -1 ";
                break;
            case 0:
                to_return += "outcome: 0 ";
                break;
            case 1:
                to_return += "outcome: 1 ";
                break;
            default:
                break;
        }
        switch (status) {
            case Game_status::RESIGN:
                to_return += "reason: resignation";
                break;
            case Game_status::CHECKMATE:
                to_return += "reason: checkmate";
                break;
            case Game_status::STALEMATE:
                to_return += "reason: stalemate";
                break;
            case Game_status::FIFTY_MOVE_RULE:
                to_return += "reason: fifty_move_rule";
                break;
            case Game_status::THREEFOLD_REPETITION:
                to_return += "reason: threefold_repetition";
                break;
            case Game_status::INSUFFICIENT_MATERIAL:
                to_return += "reason: insufficient_material";
                break;
            case Game_status::TIMEOUT:
                to_return += "reason: timeout";
                break;
            case Game_status::TIMEOUT_VS_INSUFFICIENT_MATERIAL:
                to_return += "reason: timeout_against_insufficient_material";
                break;
            case Game_status::PLAYER_DISCONNECTED:
                to_return += "reason: opponent_disconnected";
                break;
            case Game_status::ONGOING:
                to_return = "ongoing:";
                break;
        }
        to_return += " white_time: ";
        to_return += std::to_string(gp -> get_remaining_time_milliseconds(true));
        to_return += " black_time: ";
        to_return += std::to_string(gp -> get_remaining_time_milliseconds(false));
        to_return += '\n';
        return to_return;
    }
    catch (std::out_of_range& ex) {
        return "not started\n";
    }
}

void Game_server::if_disconnect(int player) {
    if (!instant_queue.empty() && player == instant_queue.front()) {
        instant_queue.pop();
    }
    if (!blitz_queue.empty() && player == blitz_queue.front()) {
        blitz_queue.pop();
    }
    if (!rapid_queue.empty() && player == rapid_queue.front()) {
        rapid_queue.pop();
    }
    if (!long_queue.empty() && player == long_queue.front()) {
        long_queue.pop();
    }
    if (player_game_map.contains(player)) {
        auto gp = player_game_map.at(player);
        gp -> if_disconnect(player);
    }
}
