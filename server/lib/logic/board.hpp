#pragma once
#include "game_status.hpp"
#include <array>
#include <vector>
#include <string>
#include <map>

class Board {
private:
    struct Position {
        std::array<char, 64> pieces{};
        int en_passant_tile;
        bool white_short_castle;
        bool white_long_castle;
        bool black_short_castle;
        bool black_long_castle;
        bool white_moving;
        bool operator==(const Position& other);
        bool operator!=(const Position& other);
        Position(std::array<std::array<char, 8>, 8> pieces,
                 int en_passant_tile,
                 bool white_short_castle,
                 bool white_long_castle,
                 bool black_short_castle,
                 bool black_long_castle,
                 bool white_moving);
    };

    std::array<std::array<char, 8>, 8> pieces{};
    std::array<std::array<char, 8>, 8> next_pieces{};
    std::array<std::array<bool, 64>, 64> valid_moves{};
    std::vector<Position> first_repetition{};
    std::vector<Position> second_repetition{};

    int en_passant_tile;
    int outcome;
    int fifty_move_rule_counter;
    Game_status status;
    bool white_short_castle;
    bool white_long_castle;
    bool black_short_castle;
    bool black_long_castle;
    bool white_moving;
    bool has_valid_move;
    bool is_check;
    bool ongoing;

    static std::pair<int, int> chess_index_to_int_pair(const std::pair<char, char>& tile);
    static std::pair<char, char> int_pair_to_chess_index(const std::pair<int, int>& indexes);
    static std::pair<char, char> two_ints_to_chess_index(int row, int col);
    static std::pair<char, char> int_to_chess_index(int tile);
    static int chess_index_to_int(const std::pair<char, char>& tile);
    static std::pair<int, int> int_to_int_pair(int tile);
    static int int_pair_to_int(const std::pair<int, int>& indexes);
    static int two_ints_to_int(int row, int col);

    void copy_board_to_next();
    bool is_piece(int row, int col, bool white, bool next);
    void set_validity(char p, int tile_from, int tile_to);

    void find_valid_moves();
    bool check_if_check(bool for_white, bool next);
    [[nodiscard]] bool check_if_checkmate() const;
    [[nodiscard]] bool check_if_stalemate() const;

    inline static const std::map<char, char> white_pieces = {
            {'P', 'P'},
            {'N', 'N'},
            {'B', 'B'},
            {'R', 'R'},
            {'Q', 'Q'},
            {'K', 'K'}
    };
    inline static const std::map<char, char> black_pieces = {
            {'P', 'p'},
            {'N', 'n'},
            {'B', 'b'},
            {'R', 'r'},
            {'Q', 'q'},
            {'K', 'k'}
    };

public:
    Board();
    bool check_if_valid(const std::pair<char, char>& from, const std::pair<char, char>& to);
    int count_material(bool white);
    bool make_move(const std::pair<char, char>& from, const std::pair<char, char>& to, char special);
    bool make_move(const std::string& from, const std::string& to, const std::string& special);
    bool make_move(const std::string& move);
    [[nodiscard]] bool is_ongoing() const;
    [[nodiscard]] bool white_halfmove() const;
    [[nodiscard]] int who_won() const;
    [[nodiscard]] Game_status get_status() const;
    std::string stringify();
    std::string stringify_oneline();
    void print_valid_moves(std::ostream& os);
    explicit Board(std::string& new_board); // if you use this, you have to ensure validity yourself (use lichess)
};

