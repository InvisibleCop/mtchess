#include <set>
#include <sstream>
#include "board.hpp"

bool Board::Position::operator==(const Board::Position& other) {
    for (int _ = 0; _ < 64; ++_) {
        if (pieces[_] != other.pieces[_]) return false;
    }
    if (en_passant_tile != other.en_passant_tile) return false;
    if (white_short_castle != other.white_short_castle) return false;
    if (white_long_castle != other.white_long_castle) return false;
    if (black_short_castle != other.black_short_castle) return false;
    if (black_long_castle != other.black_long_castle) return false;
    if (white_moving != other.white_moving) return false;
    return true;
}

bool Board::Position::operator!=(const Board::Position& other) {
    return !(*this == other);
}

Board::Position::Position(std::array<std::array<char, 8>, 8> pieces, int en_passant_tile, bool white_short_castle,
                          bool white_long_castle, bool black_short_castle, bool black_long_castle, bool white_moving) {
    for (int _1 = 0; _1 < 8; ++_1) {
        for (int _2 = 0; _2 < 8; ++_2) {
            int _ = _1 * 8 + _2;
            this -> pieces[_] = pieces[_1][_2];
        }
    }
    this -> en_passant_tile = en_passant_tile;
    this -> white_short_castle = white_short_castle;
    this -> white_long_castle = white_long_castle;
    this -> black_short_castle = black_short_castle;
    this -> black_long_castle = black_long_castle;
    this -> white_moving = white_moving;
}

std::pair<int, int> Board::chess_index_to_int_pair(const std::pair<char, char>& tile) {
    int first;
    int second;
    switch (tile.first) {
        case 'a': second = 0; break;
        case 'b': second = 1; break;
        case 'c': second = 2; break;
        case 'd': second = 3; break;
        case 'e': second = 4; break;
        case 'f': second = 5; break;
        case 'g': second = 6; break;
        case 'h': second = 7; break;
        default: second = -1; break;
    }
    switch (tile.second) {
        case '1': first = 7; break;
        case '2': first = 6; break;
        case '3': first = 5; break;
        case '4': first = 4; break;
        case '5': first = 3; break;
        case '6': first = 2; break;
        case '7': first = 1; break;
        case '8': first = 0; break;
        default: first = -1; break;
    }
    return {first, second};
}

std::pair<char, char> Board::int_pair_to_chess_index(const std::pair<int, int>& indexes) {
    char first;
    char second;
    switch (indexes.first) {
        case 0: second = '8'; break;
        case 1: second = '7'; break;
        case 2: second = '6'; break;
        case 3: second = '5'; break;
        case 4: second = '4'; break;
        case 5: second = '3'; break;
        case 6: second = '2'; break;
        case 7: second = '1'; break;
        default: second = '\0'; break;
    }
    switch (indexes.second) {
        case 0: first = 'a'; break;
        case 1: first = 'b'; break;
        case 2: first = 'c'; break;
        case 3: first = 'd'; break;
        case 4: first = 'e'; break;
        case 5: first = 'f'; break;
        case 6: first = 'g'; break;
        case 7: first = 'h'; break;
        default: first = '\0'; break;
    }
    return {first, second};
}

std::pair<char, char> Board::two_ints_to_chess_index(int row, int col) {
    return int_pair_to_chess_index({row, col});
}

std::pair<char, char> Board::int_to_chess_index(int tile) {
    int row = tile / 8;
    int col = tile % 8;
    return int_pair_to_chess_index({row, col});
}

int Board::chess_index_to_int(const std::pair<char, char>& tile) {
    auto p = chess_index_to_int_pair(tile);
    int row = p.first;
    int col = p.second;
    return row * 8 + col;
}

std::pair<int, int> Board::int_to_int_pair(int tile) {
    return {tile / 8, tile % 8};
}

int Board::int_pair_to_int(const std::pair<int, int>& indexes) {
    int row = indexes.first;
    int col = indexes.second;
    return row * 8 + col;
}

int Board::two_ints_to_int(int row, int col) {
    return row * 8 + col;
}

void Board::copy_board_to_next() {
    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            next_pieces[i][j] = pieces[i][j];
        }
    }
}

bool Board::is_piece(int row, int col, bool white, bool next) {
    std::set<char> whites;
    std::set<char> blacks;
    for (const auto& [key, val] : white_pieces) {
        whites.insert(val);
    }
    for (const auto& [key, val] : black_pieces) {
        blacks.insert(val);
    }
    const auto* ps = &pieces;
    if (next) {
        ps = &next_pieces;
    }
    if ((white && whites.contains((*ps)[row][col])) ||
        (!white && blacks.contains((*ps)[row][col]))) return true;
    return false;
}

void Board::set_validity(char p, int tile_from, int tile_to) {
    int row_from = tile_from / 8;
    int col_from = tile_from % 8;
    int row_to = tile_to / 8;
    int col_to = tile_to % 8;
    copy_board_to_next();
    next_pieces[row_from][col_from] = '.';
    next_pieces[row_to][col_to] = p;
    if (!check_if_check(white_moving, true)) {
        valid_moves[tile_from][tile_to] = true;
    }
}

void Board::find_valid_moves() {
    const auto* current = &white_pieces;
    if (!white_moving) {
        current = &black_pieces;
    }
    int tile_from;
    int tile_to;
    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            tile_from = two_ints_to_int(i, j);
            char p = pieces[i][j];
            if (p == current -> at('P')) {
                if (white_moving) {
                    if (i == 6) {
                        if (pieces[i - 1][j] == '.') {
                            tile_to = two_ints_to_int(i - 1, j);
                            set_validity(p, tile_from, tile_to);
                            if (pieces[i - 2][j] == '.') {
                                tile_to = two_ints_to_int(i - 2, j);
                                set_validity(p, tile_from, tile_to);
                            }
                        }
                    } else {
                        if (pieces[i - 1][j] == '.') {
                            tile_to = two_ints_to_int(i - 1, j);
                            set_validity(p, tile_from, tile_to);
                        }
                    }
                    if (j + 1 <= 7) {
                        tile_to = two_ints_to_int(i - 1, j + 1);
                        if (tile_to == en_passant_tile) {
                            copy_board_to_next();
                            next_pieces[i][j] = '.';
                            next_pieces[i][j + 1] = '.';
                            next_pieces[i - 1][j + 1] = p;
                            if (!check_if_check(white_moving, true)) {
                                valid_moves[tile_from][tile_to] = true;
                            }
                        } else if (is_piece(i - 1, j + 1, false, false)) {
                            set_validity(p, tile_from, tile_to);
                        }
                    }
                    if (j - 1 >= 0) {
                        tile_to = two_ints_to_int(i - 1, j - 1);
                        if (tile_to == en_passant_tile) {
                            copy_board_to_next();
                            next_pieces[i][j] = '.';
                            next_pieces[i][j - 1] = '.';
                            next_pieces[i - 1][j - 1] = p;
                            if (!check_if_check(white_moving, true)) {
                                valid_moves[tile_from][tile_to] = true;
                            }
                        }
                        if (is_piece(i - 1, j - 1, false, false)) {
                            set_validity(p, tile_from, tile_to);
                        }
                    }
                } else {
                    if (i == 1) {
                        if (pieces[i + 1][j] == '.') {
                            tile_to = two_ints_to_int(i + 1, j);
                            set_validity(p, tile_from, tile_to);
                            if (pieces[i + 2][j] == '.') {
                                tile_to = two_ints_to_int(i + 2, j);
                                set_validity(p, tile_from, tile_to);
                            }
                        }
                    } else {
                        if (pieces[i + 1][j] == '.') {
                            tile_to = two_ints_to_int(i + 1, j);
                            set_validity(p, tile_from, tile_to);
                        }
                    }
                    if (j + 1 <= 7) {
                        tile_to = two_ints_to_int(i + 1, j + 1);
                        if (tile_to == en_passant_tile) {
                            copy_board_to_next();
                            next_pieces[i][j] = '.';
                            next_pieces[i][j + 1] = '.';
                            next_pieces[i + 1][j + 1] = p;
                            if (!check_if_check(white_moving, true)) {
                                valid_moves[tile_from][tile_to] = true;
                            }
                        } else if (is_piece(i + 1, j + 1, true, false)) {
                            set_validity(p, tile_from, tile_to);
                        }
                    }
                    if (j - 1 >= 0) {
                        tile_to = two_ints_to_int(i + 1, j - 1);
                        if (tile_to == en_passant_tile) {
                            copy_board_to_next();
                            next_pieces[i][j] = '.';
                            next_pieces[i][j - 1] = '.';
                            next_pieces[i + 1][j - 1] = p;
                            if (!check_if_check(white_moving, true)) {
                                valid_moves[tile_from][tile_to] = true;
                            }
                        } else if (is_piece(i + 1, j - 1, true, false)) {
                            set_validity(p, tile_from, tile_to);
                        }
                    }
                }
            } else if (p == current -> at('N')) {
                if (i + 2 <= 7 && j + 1 <= 7 && !is_piece(i + 2, j + 1, white_moving, false)) {
                    tile_to = two_ints_to_int(i + 2, j + 1);
                    set_validity(p, tile_from, tile_to);
                }
                if (i + 2 <= 7 && j - 1 >= 0 && !is_piece(i + 2, j - 1, white_moving, false)) {
                    tile_to = two_ints_to_int(i + 2, j - 1);
                    set_validity(p, tile_from, tile_to);
                }
                if (i - 2 >= 0 && j + 1 <= 7 && !is_piece(i - 2, j + 1, white_moving, false)) {
                    tile_to = two_ints_to_int(i - 2, j + 1);
                    set_validity(p, tile_from, tile_to);
                }
                if (i - 2 >= 0 && j - 1 >= 0 && !is_piece(i - 2, j - 1, white_moving, false)) {
                    tile_to = two_ints_to_int(i - 2, j - 1);
                    set_validity(p, tile_from, tile_to);
                }
                if (i + 1 <= 7 && j + 2 <= 7 && !is_piece(i + 1, j + 2, white_moving, false)) {
                    tile_to = two_ints_to_int(i + 1, j + 2);
                    set_validity(p, tile_from, tile_to);
                }
                if (i + 1 <= 7 && j - 2 >= 0 && !is_piece(i + 1, j - 2, white_moving, false)) {
                    tile_to = two_ints_to_int(i + 1, j - 2);
                    set_validity(p, tile_from, tile_to);
                }
                if (i - 1 >= 0 && j + 2 <= 7 && !is_piece(i - 1, j + 2, white_moving, false)) {
                    tile_to = two_ints_to_int(i - 1, j + 2);
                    set_validity(p, tile_from, tile_to);
                }
                if (i - 1 >= 0 && j - 2 >= 0 && !is_piece(i - 1, j - 2, white_moving, false)) {
                    tile_to = two_ints_to_int(i - 1, j - 2);
                    set_validity(p, tile_from, tile_to);
                }
            } else if (p == current -> at('B')) {
                int row, col;
                row = i + 1;
                col = j + 1;
                while (row <= 7 && col <= 7) {
                    if (is_piece(row, col, white_moving, false)) {
                        break;
                    } else if (is_piece(row, col, !white_moving, false)) {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                        break;
                    } else {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                    }
                    ++row;
                    ++col;
                }
                row = i + 1;
                col = j - 1;
                while (row <= 7 && col >= 0) {
                    if (is_piece(row, col, white_moving, false)) {
                        break;
                    } else if (is_piece(row, col, !white_moving, false)) {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                        break;
                    } else {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                    }
                    ++row;
                    --col;
                }
                row = i - 1;
                col = j + 1;
                while (row >= 0 && col <= 7) {
                    if (is_piece(row, col, white_moving, false)) {
                        break;
                    } else if (is_piece(row, col, !white_moving, false)) {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                        break;
                    } else {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                    }
                    --row;
                    ++col;
                }
                row = i - 1;
                col = j - 1;
                while (row >= 0 && col >= 0) {
                    if (is_piece(row, col, white_moving, false)) {
                        break;
                    } else if (is_piece(row, col, !white_moving, false)) {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                        break;
                    } else {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                    }
                    --row;
                    --col;
                }
            } else if (p == current -> at('R')) {
                int row, col;
                row = i + 1;
                col = j;
                while (row <= 7) {
                    if (is_piece(row, col, white_moving, false)) {
                        break;
                    } else if (is_piece(row, col, !white_moving, false)) {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                        break;
                    } else {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                    }
                    ++row;
                }
                row = i - 1;
                col = j;
                while (row >= 0) {
                    if (is_piece(row, col, white_moving, false)) {
                        break;
                    } else if (is_piece(row, col, !white_moving, false)) {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                        break;
                    } else {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                    }
                    --row;
                }
                row = i;
                col = j + 1;
                while (col <= 7) {
                    if (is_piece(row, col, white_moving, false)) {
                        break;
                    } else if (is_piece(row, col, !white_moving, false)) {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                        break;
                    } else {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                    }
                    ++col;
                }
                row = i;
                col = j - 1;
                while (col >= 0) {
                    if (is_piece(row, col, white_moving, false)) {
                        break;
                    } else if (is_piece(row, col, !white_moving, false)) {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                        break;
                    } else {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                    }
                    --col;
                }
            } else if (p == current -> at('Q')) {
                int row, col;
                row = i + 1;
                col = j + 1;
                while (row <= 7 && col <= 7) {
                    if (is_piece(row, col, white_moving, false)) {
                        break;
                    } else if (is_piece(row, col, !white_moving, false)) {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                        break;
                    } else {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                    }
                    ++row;
                    ++col;
                }
                row = i + 1;
                col = j - 1;
                while (row <= 7 && col >= 0) {
                    if (is_piece(row, col, white_moving, false)) {
                        break;
                    } else if (is_piece(row, col, !white_moving, false)) {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                        break;
                    } else {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                    }
                    ++row;
                    --col;
                }
                row = i - 1;
                col = j + 1;
                while (row >= 0 && col <= 7) {
                    if (is_piece(row, col, white_moving, false)) {
                        break;
                    } else if (is_piece(row, col, !white_moving, false)) {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                        break;
                    } else {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                    }
                    --row;
                    ++col;
                }
                row = i - 1;
                col = j - 1;
                while (row >= 0 && col >= 0) {
                    if (is_piece(row, col, white_moving, false)) {
                        break;
                    } else if (is_piece(row, col, !white_moving, false)) {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                        break;
                    } else {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                    }
                    --row;
                    --col;
                }
                row = i + 1;
                col = j;
                while (row <= 7) {
                    if (is_piece(row, col, white_moving, false)) {
                        break;
                    } else if (is_piece(row, col, !white_moving, false)) {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                        break;
                    } else {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                    }
                    ++row;
                }
                row = i - 1;
                col = j;
                while (row >= 0) {
                    if (is_piece(row, col, white_moving, false)) {
                        break;
                    } else if (is_piece(row, col, !white_moving, false)) {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                        break;
                    } else {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                    }
                    --row;
                }
                row = i;
                col = j + 1;
                while (col <= 7) {
                    if (is_piece(row, col, white_moving, false)) {
                        break;
                    } else if (is_piece(row, col, !white_moving, false)) {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                        break;
                    } else {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                    }
                    ++col;
                }
                row = i;
                col = j - 1;
                while (col >= 0) {
                    if (is_piece(row, col, white_moving, false)) {
                        break;
                    } else if (is_piece(row, col, !white_moving, false)) {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                        break;
                    } else {
                        tile_to = two_ints_to_int(row, col);
                        set_validity(p, tile_from, tile_to);
                    }
                    --col;
                }
            } else if (p == current -> at('K')) {
                if (i + 1 <= 7 && j + 1 <= 7 && pieces[i + 1][j + 1] == '.') {
                    tile_to = two_ints_to_int(i + 1, j + 1);
                    set_validity(p, tile_from, tile_to);
                }
                if (i + 1 <= 7 && j - 1 >= 0 && pieces[i + 1][j - 1] == '.') {
                    tile_to = two_ints_to_int(i + 1, j - 1);
                    set_validity(p, tile_from, tile_to);
                }
                if (i - 1 >= 0 && j + 1 <= 7 && pieces[i - 1][j + 1] == '.') {
                    tile_to = two_ints_to_int(i - 1, j + 1);
                    set_validity(p, tile_from, tile_to);
                }
                if (i - 1 >= 0 && j - 1 >= 0 && pieces[i - 1][j - 1] == '.') {
                    tile_to = two_ints_to_int(i - 1, j - 1);
                    set_validity(p, tile_from, tile_to);
                }
                if (i + 1 <= 7 && pieces[i + 1][j] == '.') {
                    tile_to = two_ints_to_int(i + 1, j);
                    set_validity(p, tile_from, tile_to);
                }
                if (i - 1 >= 0 && pieces[i - 1][j] == '.') {
                    tile_to = two_ints_to_int(i - 1, j);
                    set_validity(p, tile_from, tile_to);
                }
                if (j + 1 <= 7 && pieces[i][j + 1] == '.') {
                    tile_to = two_ints_to_int(i, j + 1);
                    set_validity(p, tile_from, tile_to);
                }
                if (j - 1 >= 0 && pieces[i][j - 1] == '.') {
                    tile_to = two_ints_to_int(i, j - 1);
                    set_validity(p, tile_from, tile_to);
                }
                if (white_moving && !check_if_check(true, false)) {
                    if (white_short_castle) {
                        if (pieces[7][5] == '.' && pieces[7][6] == '.') {
                            copy_board_to_next();
                            next_pieces[7][4] = '.';
                            next_pieces[7][5] = p;
                            if (!check_if_check(true, true)) {
                                copy_board_to_next();
                                next_pieces[7][4] = '.';
                                next_pieces[7][5] = white_pieces.at('R');
                                next_pieces[7][6] = p;
                                next_pieces[7][7] = '.';
                                if (!check_if_check(true, true)) {
                                    tile_to = two_ints_to_int(7, 6);
                                    valid_moves[tile_from][tile_to] = true;
                                }
                            }
                        }
                    }
                    if (white_long_castle) {
                        if (pieces[7][3] == '.' && pieces[7][2] == '.' && pieces[7][1] == '.') {
                            copy_board_to_next();
                            next_pieces[7][4] = '.';
                            next_pieces[7][3] = p;
                            if (!check_if_check(true, true)) {
                                copy_board_to_next();
                                next_pieces[7][4] = '.';
                                next_pieces[7][3] = white_pieces.at('R');
                                next_pieces[7][2] = p;
                                next_pieces[7][0] = '.';
                                if (!check_if_check(true, true)) {
                                    tile_to = two_ints_to_int(7, 2);
                                    valid_moves[tile_from][tile_to] = true;
                                }
                            }
                        }
                    }
                } else if (!white_moving && !check_if_check(false, false)) {
                    if (black_short_castle) {
                        if (pieces[0][5] == '.' && pieces[0][6] == '.') {
                            copy_board_to_next();
                            next_pieces[0][4] = '.';
                            next_pieces[0][5] = p;
                            if (!check_if_check(false, true)) {
                                copy_board_to_next();
                                next_pieces[0][4] = '.';
                                next_pieces[0][5] = black_pieces.at('R');
                                next_pieces[0][6] = p;
                                next_pieces[0][7] = '.';
                                if (!check_if_check(false, true)) {
                                    tile_to = two_ints_to_int(0, 6);
                                    valid_moves[tile_from][tile_to] = true;
                                }
                            }
                        }
                    }
                    if (black_long_castle) {
                        if (pieces[0][3] == '.' && pieces[0][2] == '.' && pieces[0][1] == '.') {
                            copy_board_to_next();
                            next_pieces[0][4] = '.';
                            next_pieces[0][3] = p;
                            if (!check_if_check(false, true)) {
                                copy_board_to_next();
                                next_pieces[0][4] = '.';
                                next_pieces[0][3] = black_pieces.at('R');
                                next_pieces[0][2] = p;
                                next_pieces[0][0] = '.';
                                if (!check_if_check(false, true)) {
                                    tile_to = two_ints_to_int(0, 2);
                                    valid_moves[tile_from][tile_to] = true;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

bool Board::check_if_check(bool for_white, bool next) {
    const auto* current = &white_pieces;
    const auto* opponent = &black_pieces;
    const auto* ps = &pieces;
    if (for_white) {
        current = &black_pieces;
        opponent = &white_pieces;
    }
    if (next) {
        ps = &next_pieces;
    }
    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            char p = (*ps)[i][j];
            if (p == current -> at('P')) {
                if (for_white) {
                    if (j + 1 <= 7) {
                        if ((*ps)[i + 1][j + 1] == opponent -> at('K')) {
                            return true;
                        }
                    }
                    if (j - 1 >= 0) {
                        if ((*ps)[i + 1][j - 1] == opponent -> at('K')) {
                            return true;
                        }
                    }
                } else {
                    if (j + 1 <= 7) {
                        if ((*ps)[i - 1][j + 1] == opponent -> at('K')) {
                            return true;
                        }
                    }
                    if (j - 1 >= 0) {
                        if ((*ps)[i - 1][j - 1] == opponent -> at('K')) {
                            return true;
                        }
                    }
                }
            } else if (p == current -> at('N')) {
                if (i + 2 <= 7 && j + 1 <= 7) {
                    if ((*ps)[i + 2][j + 1] == opponent -> at('K')) {
                        return true;
                    }
                }
                if (i + 2 <= 7 && j - 1 >= 0) {
                    if ((*ps)[i + 2][j - 1] == opponent -> at('K')) {
                        return true;
                    }
                }
                if (i - 2 >= 0 && j + 1 <= 7) {
                    if ((*ps)[i - 2][j + 1] == opponent -> at('K')) {
                        return true;
                    }
                }
                if (i - 2 >= 0 && j - 1 >= 0) {
                    if ((*ps)[i - 2][j - 1] == opponent -> at('K')) {
                        return true;
                    }
                }
                if (i + 1 <= 7 && j + 2 <= 7) {
                    if ((*ps)[i + 1][j + 2] == opponent -> at('K')) {
                        return true;
                    }
                }
                if (i + 1 <= 7 && j - 2 >= 0) {
                    if ((*ps)[i + 1][j - 2] == opponent -> at('K')) {
                        return true;
                    }
                }
                if (i - 1 >= 0 && j + 2 <= 7) {
                    if ((*ps)[i - 1][j + 2] == opponent -> at('K')) {
                        return true;
                    }
                }
                if (i - 1 >= 0 && j - 2 >= 0) {
                    if ((*ps)[i - 1][j - 2] == opponent -> at('K')) {
                        return true;
                    }
                }
            } else if (p == current -> at('B')) {
                int row, col;
                row = i + 1;
                col = j + 1;
                while (row <= 7 && col <= 7) {
                    if ((*ps)[row][col] == opponent -> at('K')) {
                        return true;
                    } else if (is_piece(row, col, !for_white, next) ||
                               is_piece(row, col, for_white, next)) {
                        break;
                    }
                    ++row;
                    ++col;
                }
                row = i + 1;
                col = j - 1;
                while (row <= 7 && col >= 0) {
                    if ((*ps)[row][col] == opponent -> at('K')) {
                        return true;
                    } else if (is_piece(row, col, !for_white, next) ||
                               is_piece(row, col, for_white, next)) {
                        break;
                    }
                    ++row;
                    --col;
                }
                row = i - 1;
                col = j + 1;
                while (row >= 0 && col <= 7) {
                    if ((*ps)[row][col] == opponent -> at('K')) {
                        return true;
                    } else if (is_piece(row, col, !for_white, next) ||
                               is_piece(row, col, for_white, next)) {
                        break;
                    }
                    --row;
                    ++col;
                }
                row = i - 1;
                col = j - 1;
                while (row >= 0 && col >= 0) {
                    if ((*ps)[row][col] == opponent -> at('K')) {
                        return true;
                    } else if (is_piece(row, col, !for_white, next) ||
                               is_piece(row, col, for_white, next)) {
                        break;
                    }
                    --row;
                    --col;
                }
            } else if (p == current -> at('R')) {
                int row, col;
                row = i + 1;
                col = j;
                while (row <= 7) {
                    if ((*ps)[row][col] == opponent -> at('K')) {
                        return true;
                    } else if (is_piece(row, col, !for_white, next) ||
                               is_piece(row, col, for_white, next)) {
                        break;
                    }
                    ++row;
                }
                row = i - 1;
                col = j;
                while (row >= 0) {
                    if ((*ps)[row][col] == opponent -> at('K')) {
                        return true;
                    } else if (is_piece(row, col, !for_white, next) ||
                               is_piece(row, col, for_white, next)) {
                        break;
                    }
                    --row;
                }
                row = i;
                col = j + 1;
                while (col <= 7) {
                    if ((*ps)[row][col] == opponent -> at('K')) {
                        return true;
                    } else if (is_piece(row, col, !for_white, next) ||
                               is_piece(row, col, for_white, next)) {
                        break;
                    }
                    ++col;
                }
                row = i;
                col = j - 1;
                while (col >= 0) {
                    if ((*ps)[row][col] == opponent -> at('K')) {
                        return true;
                    } else if (is_piece(row, col, !for_white, next) ||
                               is_piece(row, col, for_white, next)) {
                        break;
                    }
                    --col;
                }
            } else if (p == current -> at('Q')) {
                int row, col;
                row = i + 1;
                col = j + 1;
                while (row <= 7 && col <= 7) {
                    if ((*ps)[row][col] == opponent -> at('K')) {
                        return true;
                    } else if (is_piece(row, col, !for_white, next) ||
                               is_piece(row, col, for_white, next)) {
                        break;
                    }
                    ++row;
                    ++col;
                }
                row = i + 1;
                col = j - 1;
                while (row <= 7 && col >= 0) {
                    if ((*ps)[row][col] == opponent -> at('K')) {
                        return true;
                    } else if (is_piece(row, col, !for_white, next) ||
                               is_piece(row, col, for_white, next)) {
                        break;
                    }
                    ++row;
                    --col;
                }
                row = i - 1;
                col = j + 1;
                while (row >= 0 && col <= 7) {
                    if ((*ps)[row][col] == opponent -> at('K')) {
                        return true;
                    } else if (is_piece(row, col, !for_white, next) ||
                               is_piece(row, col, for_white, next)) {
                        break;
                    }
                    --row;
                    ++col;
                }
                row = i - 1;
                col = j - 1;
                while (row >= 0 && col >= 0) {
                    if ((*ps)[row][col] == opponent -> at('K')) {
                        return true;
                    } else if (is_piece(row, col, !for_white, next) ||
                               is_piece(row, col, for_white, next)) {
                        break;
                    }
                    --row;
                    --col;
                }
                row = i + 1;
                col = j;
                while (row <= 7) {
                    if ((*ps)[row][col] == opponent -> at('K')) {
                        return true;
                    } else if (is_piece(row, col, !for_white, next) ||
                               is_piece(row, col, for_white, next)) {
                        break;
                    }
                    ++row;
                }
                row = i - 1;
                col = j;
                while (row >= 0) {
                    if ((*ps)[row][col] == opponent -> at('K')) {
                        return true;
                    } else if (is_piece(row, col, !for_white, next) ||
                               is_piece(row, col, for_white, next)) {
                        break;
                    }
                    --row;
                }
                row = i;
                col = j + 1;
                while (col <= 7) {
                    if ((*ps)[row][col] == opponent -> at('K')) {
                        return true;
                    } else if (is_piece(row, col, !for_white, next) ||
                               is_piece(row, col, for_white, next)) {
                        break;
                    }
                    ++col;
                }
                row = i;
                col = j - 1;
                while (col >= 0) {
                    if ((*ps)[row][col] == opponent -> at('K')) {
                        return true;
                    } else if (is_piece(row, col, !for_white, next) ||
                               is_piece(row, col, for_white, next)) {
                        break;
                    }
                    --col;
                }
            } else if (p == current -> at('K')) {
                if (i + 1 <= 7 && j + 1 <= 7) {
                    if ((*ps)[i + 1][j + 1] == opponent -> at('K')) {
                        return true;
                    }
                }
                if (i + 1 <= 7 && j - 1 >= 0) {
                    if ((*ps)[i + 1][j - 1] == opponent -> at('K')) {
                        return true;
                    }
                }
                if (i - 1 >= 0 && j + 1 <= 7) {
                    if ((*ps)[i - 1][j + 1] == opponent -> at('K')) {
                        return true;
                    }
                }
                if (i - 1 >= 0 && j - 1 >= 0) {
                    if ((*ps)[i - 1][j - 1] == opponent -> at('K')) {
                        return true;
                    }
                }
                if (i + 1 <= 7) {
                    if ((*ps)[i + 1][j] == opponent -> at('K')) {
                        return true;
                    }
                }
                if (i - 1 >= 0) {
                    if ((*ps)[i - 1][j] == opponent -> at('K')) {
                        return true;
                    }
                }
                if (j + 1 <= 7) {
                    if ((*ps)[i][j + 1] == opponent -> at('K')) {
                        return true;
                    }
                }
                if (j - 1 >= 0) {
                    if ((*ps)[i][j - 1] == opponent -> at('K')) {
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

bool Board::check_if_checkmate() const {
    return !has_valid_move && is_check;
}

bool Board::check_if_stalemate() const {
    return !has_valid_move && !is_check;
}

Board::Board() {
    pieces[0][0] = black_pieces.at('R');
    pieces[0][1] = black_pieces.at('N');
    pieces[0][2] = black_pieces.at('B');
    pieces[0][3] = black_pieces.at('Q');
    pieces[0][4] = black_pieces.at('K');
    pieces[0][5] = black_pieces.at('B');
    pieces[0][6] = black_pieces.at('N');
    pieces[0][7] = black_pieces.at('R');
    for (int j = 0; j < 8; ++j) {
        pieces[1][j] = black_pieces.at('P');
    }
    for (int i = 2; i < 6; ++i) {
        for (int j = 0; j < 8; ++j) {
            pieces[i][j] = '.';
        }
    }
    for (int j = 0; j < 8; ++j) {
        pieces[6][j] = white_pieces.at('P');
    }
    pieces[7][0] = white_pieces.at('R');
    pieces[7][1] = white_pieces.at('N');
    pieces[7][2] = white_pieces.at('B');
    pieces[7][3] = white_pieces.at('Q');
    pieces[7][4] = white_pieces.at('K');
    pieces[7][5] = white_pieces.at('B');
    pieces[7][6] = white_pieces.at('N');
    pieces[7][7] = white_pieces.at('R');

    for (auto& rank : next_pieces) {
        for (auto& p : rank) {
            p = '.';
        }
    }

    for (auto& arr : valid_moves) {
        arr.fill(false);
    }
    en_passant_tile = -1;
    outcome = 0;
    fifty_move_rule_counter = 100;
    status = Game_status::ONGOING;
    white_short_castle = true;
    white_long_castle = true;
    black_short_castle = true;
    black_long_castle = true;
    white_moving = true;
    has_valid_move = true;
    is_check = false;
    ongoing = true;

    find_valid_moves();
    Position this_position(pieces,
                           en_passant_tile,
                           white_short_castle,
                           white_long_castle,
                           black_short_castle,
                           black_long_castle,
                           white_moving);
    first_repetition.push_back(std::move(this_position));
}

bool Board::check_if_valid(const std::pair<char, char>& from, const std::pair<char, char>& to) {
    int tile_from = chess_index_to_int(from);
    int tile_to = chess_index_to_int(to);
    return valid_moves[tile_from][tile_to];
}

int Board::count_material(bool white) {
    const auto* current = &white_pieces;
    if (!white) {
        current = &black_pieces;
    }
    int material = 0;
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
            if (is_piece(row, col, white, false)) {
                if (pieces[row][col] == current -> at('K')) {
                    continue;
                } else if (pieces[row][col] == current -> at('B')) {
                    material += 1;
                } else if (pieces[row][col] == current -> at('N')) {
                    material += 2;
                } else {
                    material += 5;
                }
            }
        }
    }
    return material;
}

bool Board::make_move(const std::pair<char, char>& from, const std::pair<char, char>& to, char special) {
    int tile_from = chess_index_to_int(from);
    int tile_to = chess_index_to_int(to);
    if (tile_from < 0 || tile_to < 0) {
        return false;
    }
    int row_from = tile_from / 8;
    int col_from = tile_from % 8;
    int row_to = tile_to / 8;
    int col_to = tile_to % 8;
    bool en_passant_possible = false;
    bool special_move = false;
    bool reset_fifty_move = false;
    if (valid_moves[tile_from][tile_to]) {
        if (pieces[row_from][col_from] == white_pieces.at('P') ||
            pieces[row_from][col_from] == black_pieces.at('P') ||
            pieces[row_to][col_to] != '.') {
            reset_fifty_move = true;
        }
        if (white_moving && pieces[row_from][col_from] == white_pieces.at('P')) {
            if (row_from == 1 && row_to == 0) {
                if (special == 'Q' ||
                    special == 'R' ||
                    special == 'B' ||
                    special == 'N') {
                    pieces[row_from][col_from] = '.';
                    pieces[row_to][col_to] = white_pieces.at(special);
                    special_move = true;
                } else {
                    return false;
                }
            } else if (tile_to == en_passant_tile) {
                pieces[row_from][col_from] = '.';
                pieces[row_from][col_to] = '.';
                pieces[row_to][col_to] = white_pieces.at('P');
                special_move = true;
            } else if (row_from == 6 && row_to == 4) {
                en_passant_tile = two_ints_to_int(5, col_to);
                en_passant_possible = true;
            }
        } else if (!white_moving && pieces[row_from][col_from] == black_pieces.at('P')) {
            if (row_from == 6 && row_to == 7) {
                if (special == 'Q' ||
                    special == 'R' ||
                    special == 'B' ||
                    special == 'N') {
                    pieces[row_from][col_from] = '.';
                    pieces[row_to][col_to] = black_pieces.at(special);
                    special_move = true;
                } else {
                    return false;
                }
            } else if (tile_to == en_passant_tile) {
                pieces[row_from][col_from] = '.';
                pieces[row_from][col_to] = '.';
                pieces[row_to][col_to] = black_pieces.at('P');
                special_move = true;
            } else if (row_from == 1 && row_to == 3) {
                en_passant_tile = two_ints_to_int(2, col_to);
                en_passant_possible = true;
            }
        } else {
            if (tile_from == two_ints_to_int(0, 4) && (black_long_castle || black_short_castle)) {
                if (tile_to == two_ints_to_int(0, 6) && black_short_castle) {
                    pieces[0][4] = '.';
                    pieces[0][5] = black_pieces.at('R');
                    pieces[0][6] = black_pieces.at('K');
                    pieces[0][7] = '.';
                    special_move = true;
                } else if (tile_to == two_ints_to_int(0, 2) && black_long_castle) {
                    pieces[0][4] = '.';
                    pieces[0][3] = black_pieces.at('R');
                    pieces[0][2] = black_pieces.at('K');
                    pieces[0][0] = '.';
                    special_move = true;
                }
                black_long_castle = false;
                black_short_castle = false;
            } else if ((tile_from == two_ints_to_int(0, 0) || tile_to == two_ints_to_int(0, 0)) && black_long_castle) {
                black_long_castle = false;
            } else if ((tile_from == two_ints_to_int(0, 7) || tile_to == two_ints_to_int(0, 7)) && black_short_castle) {
                black_short_castle = false;
            } else if (tile_from == two_ints_to_int(7, 4) && (white_long_castle || white_short_castle)) {
                if (tile_to == two_ints_to_int(7, 6) && white_short_castle) {
                    pieces[7][4] = '.';
                    pieces[7][5] = white_pieces.at('R');
                    pieces[7][6] = white_pieces.at('K');
                    pieces[7][7] = '.';
                    special_move = true;
                } else if (tile_to == two_ints_to_int(7, 2) && white_long_castle) {
                    pieces[7][4] = '.';
                    pieces[7][3] = white_pieces.at('R');
                    pieces[7][2] = white_pieces.at('K');
                    pieces[7][0] = '.';
                    special_move = true;
                }
                white_long_castle = false;
                white_short_castle = false;
            } else if ((tile_from == two_ints_to_int(7, 0) || tile_to == two_ints_to_int(7, 0)) && white_long_castle) {
                white_long_castle = false;
            } else if ((tile_from == two_ints_to_int(7, 7) || tile_to == two_ints_to_int(7, 7)) && white_short_castle) {
                white_short_castle = false;
            }
        }
        if (!special_move) {
            pieces[row_to][col_to] = pieces[row_from][col_from];
            pieces[row_from][col_from] = '.';
        }
        white_moving = !white_moving;
        is_check = check_if_check(white_moving, false);
        has_valid_move = false;
        for (auto& arr : valid_moves) {
            arr.fill(false);
        }
        find_valid_moves();
        for (int _1 = 0; _1 < 64; ++_1) {
            for (int _2 = 0; _2 < 64; ++_2) {
                if (valid_moves[_1][_2]) {
                    has_valid_move = true;
                    break;
                }
            }
            if (has_valid_move) {
                break;
            }
        }
        if (check_if_checkmate()) {
            outcome = white_moving ? -1 : 1;
            ongoing = false;
            status = Game_status::CHECKMATE;
        }
        if (check_if_stalemate()) {
            ongoing = false;
            status = Game_status::STALEMATE;
        }
        if (!en_passant_possible) {
            en_passant_tile = -1;
        }
        bool two_repetitions = false;
        bool three_repetitions = false;
        Position this_position(pieces,
                               en_passant_tile,
                               white_short_castle,
                               white_long_castle,
                               black_short_castle,
                               black_long_castle,
                               white_moving);
        for (auto x : first_repetition) {
            if (x == this_position) {
                two_repetitions = true;
                break;
            }
        }
        if (!two_repetitions) {
            first_repetition.push_back(std::move(this_position));
        } else {
            for (auto x : second_repetition) {
                if (x == this_position) {
                    three_repetitions = true;
                    break;
                }
            }
            if (!three_repetitions) {
                second_repetition.push_back(std::move(this_position));
            } else {
                ongoing = false;
                status = Game_status::THREEFOLD_REPETITION;
            }
        }
        --fifty_move_rule_counter;
        if (reset_fifty_move) {
            fifty_move_rule_counter = 100;
        }
        if (fifty_move_rule_counter == 0) {
            ongoing = false;
            status = Game_status::FIFTY_MOVE_RULE;
        }
        int white_material = count_material(true);
        int black_material = count_material(false);
        if (white_material <= 2 && black_material == 0) {
            ongoing = false;
            status = Game_status::INSUFFICIENT_MATERIAL;
        } else if (white_material == 0 && black_material <= 2) {
            ongoing = false;
            status = Game_status::INSUFFICIENT_MATERIAL;
        }
        return true;
    } else {
        return false;
    }
}

bool Board::make_move(const std::string& from, const std::string& to, const std::string& special) {
    static const std::set<std::string> valid_queen_promotion_strings  = {"Q", "=Q", "q", "=q", "Queen", "=Queen", "queen", "=queen"};
    static const std::set<std::string> valid_rook_promotion_strings   = {"R", "=R", "r", "=r", "Rook", "=Rook", "rook", "=rook"};
    static const std::set<std::string> valid_bishop_promotion_strings = {"B", "=B", "b", "=b", "Bishop", "=Bishop", "bishop", "=bishop"};
    static const std::set<std::string> valid_knight_promotion_strings = {"N", "=N", "n", "=n", "Knight", "=Knight", "knight", "=knight"};
    if (from.length() == 2 && to.length() == 2) {
        if (valid_queen_promotion_strings.contains(special)) {
            return make_move({from[0], from[1]}, {to[0], to[1]}, 'Q');
        } else if (valid_rook_promotion_strings.contains(special)) {
            return make_move({from[0], from[1]}, {to[0], to[1]}, 'R');
        } else if (valid_bishop_promotion_strings.contains(special)) {
            return make_move({from[0], from[1]}, {to[0], to[1]}, 'B');
        } else if (valid_knight_promotion_strings.contains(special)) {
            return make_move({from[0], from[1]}, {to[0], to[1]}, 'N');
        } else {
            return make_move({from[0], from[1]}, {to[0], to[1]}, '\0');
        }
    } else {
        return false;
    }
}

bool Board::make_move(const std::string& move) {
    if (move == "!") {
        outcome = white_moving ? -1 : 1;
        ongoing = false;
        status = Game_status::RESIGN;
        return true;
    }
    std::stringstream stream(move);
    std::string from;
    std::string to;
    std::string special;
    std::string buf;
    stream >> from;
    stream >> to;
    stream >> special;
    if (stream >> buf) {
        return false;
    }
    return make_move(from, to, special);
}

bool Board::is_ongoing() const {
    return ongoing;
}

bool Board::white_halfmove() const {
    return white_moving;
}

int Board::who_won() const {
    return outcome;
}

Game_status Board::get_status() const {
    return status;
}

std::string Board::stringify() {
    std::string to_return;
    for (auto& rank : pieces) {
        for (char p : rank) {
            to_return += p;
        }
        to_return += '\n';
    }

    return to_return;
}

void Board::print_valid_moves(std::ostream& os) {
    for (int i1 = 7; i1 >= 0; --i1) {
        for (int j1 = 0; j1 < 8; ++j1) {
            int _1 = int_pair_to_int({i1, j1});
            std::pair<char, char> chess_tile_from = int_to_chess_index(_1);
            os << chess_tile_from.first << chess_tile_from.second << ": ";
            for (int i2 = 7; i2 >= 0; --i2) {
                for (int j2 = 0; j2 < 8; ++j2) {
                    int _2 = int_pair_to_int({i2, j2});
                    if (valid_moves[_1][_2]) {
                        std::pair<char, char> chess_tile_to = int_to_chess_index(_2);
                        os << chess_tile_to.first << chess_tile_to.second << ' ';
                    }
                }
            }
            os << std::endl;
        }
    }
}

Board::Board(std::string& new_board) { // if you use this, you have to ensure validity yourself (use lichess)
    if (new_board.length() != 64) {
        throw std::runtime_error("board length must be 64");
    } else {
        for (int i = 0; i < 64; ++i) {
            int row = i / 8;
            int col = i % 8;
            pieces[row][col] = new_board[i];
        }
        en_passant_tile = -1;
        outcome = 0;
        fifty_move_rule_counter = 100;
        status = Game_status::ONGOING;
        white_short_castle = false;
        white_long_castle = false;
        black_short_castle = false;
        black_long_castle = false;
        if (pieces[0][4] == black_pieces.at('K')) {
            if (pieces[0][0] == black_pieces.at('R')) {
                black_long_castle = true;
            }
            if (pieces[0][7] == black_pieces.at('R')) {
                black_short_castle = true;
            }
        }
        if (pieces[7][4] == white_pieces.at('K')) {
            if (pieces[7][0] == white_pieces.at('R')) {
                white_long_castle = true;
            }
            if (pieces[7][7] == white_pieces.at('R')) {
                white_short_castle = true;
            }
        }
        white_moving = true;
        ongoing = true;
        is_check = check_if_check(white_moving, false);
        has_valid_move = false;
        for (auto& arr : valid_moves) {
            arr.fill(false);
        }
        find_valid_moves();
        for (int _1 = 0; _1 < 64; ++_1) {
            for (int _2 = 0; _2 < 64; ++_2) {
                if (valid_moves[_1][_2]) {
                    has_valid_move = true;
                    break;
                }
            }
            if (has_valid_move) {
                break;
            }
        }
        if (check_if_checkmate()) {
            outcome = -1;
            ongoing = false;
            status = Game_status::CHECKMATE;
        }
        if (check_if_stalemate()) {
            ongoing = false;
            status = Game_status::STALEMATE;
        }
        int white_material = count_material(true);
        int black_material = count_material(false);
        if (white_material <= 2 && black_material == 0) {
            ongoing = false;
            status = Game_status::INSUFFICIENT_MATERIAL;
        } else if (white_material == 0 && black_material <= 2) {
            ongoing = false;
            status = Game_status::INSUFFICIENT_MATERIAL;
        }
        Position this_position(pieces,
                               en_passant_tile,
                               white_short_castle,
                               white_long_castle,
                               black_short_castle,
                               black_long_castle,
                               white_moving);
        first_repetition.push_back(std::move(this_position));
    }
}



