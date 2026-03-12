#include "lib/board.hpp"
#include "lib/game.hpp"
#include "gtest/gtest.h"
#include <thread>

TEST(BoardLogicTest, EnPassantTest) {
    Board board;
    ASSERT_TRUE(board.make_move("e2 e4"));
    ASSERT_TRUE(board.make_move("e7 e5")); // 1.    e4      e5
    ASSERT_TRUE(board.make_move("d2 d4"));
    ASSERT_TRUE(board.make_move("e5 d4")); // 2.    d4      exd4
    ASSERT_TRUE(board.make_move("c2 c4"));
    ASSERT_TRUE(board.make_move("d4 c3")); // 3.    c4      dxc3 <- en passant
    std::cout << board.stringify() << std::endl;
    ASSERT_EQ(board.get_status(), Game_status::ONGOING);
}

TEST(BoardLogicTest, InvalidEnPassantTest) {
    Board board;
    ASSERT_TRUE(board.make_move("e2 e4"));
    ASSERT_TRUE(board.make_move("e7 e5")); // 1.    e4      e5
    ASSERT_TRUE(board.make_move("d2 d4"));
    ASSERT_TRUE(board.make_move("e5 d4")); // 2.    d4      exd4
    ASSERT_TRUE(board.make_move("c2 c4"));
    ASSERT_TRUE(board.make_move("a7 a5")); // 3.    c4      a5
    ASSERT_TRUE(board.make_move("a2 a4"));
    ASSERT_FALSE(board.make_move("d4 c3"));// 4.    a4      dxc3 <- is not allowed
    std::cout << board.stringify() << std::endl;
    ASSERT_EQ(board.get_status(), Game_status::ONGOING);
}

TEST(BoardLogicTest, CheckmateTest) { // child's mate
    Board board;
    ASSERT_TRUE(board.make_move("g2 g4"));
    ASSERT_TRUE(board.make_move("e7 e5")); // 1.    g4      e5
    ASSERT_TRUE(board.make_move("f2 f3"));
    ASSERT_TRUE(board.make_move("d8 h4")); // 2.    f3      Qh4#
    std::cout << board.stringify() << std::endl;
    ASSERT_FALSE(board.is_ongoing());
    ASSERT_EQ(board.who_won(), -1);              // 0-1
    ASSERT_EQ(board.get_status(), Game_status::CHECKMATE);
}

TEST(BoardLogicTest, StalemateTest) {
    Board board;
    ASSERT_TRUE(board.make_move("e2 e4"));
    ASSERT_TRUE(board.make_move("e7 e5")); // 1.    e4      e5
    ASSERT_TRUE(board.make_move("d1 h5"));
    ASSERT_TRUE(board.make_move("d7 d5")); // 2.    Qh5     d5
    ASSERT_TRUE(board.make_move("h5 e5"));
    ASSERT_TRUE(board.make_move("d8 e7")); // 3.    Qxe5+   Qe7
    ASSERT_TRUE(board.make_move("e5 d5"));
    ASSERT_TRUE(board.make_move("g8 f6")); // 4.    Qxd5    Nf6
    ASSERT_TRUE(board.make_move("d5 b7"));
    ASSERT_TRUE(board.make_move("f6 d5")); // 5.    Qxb7    Nd5
    ASSERT_TRUE(board.make_move("b7 d5"));
    ASSERT_TRUE(board.make_move("e7 e6")); // 6.    Qxd5    Qe6
    ASSERT_TRUE(board.make_move("d5 a8"));
    ASSERT_TRUE(board.make_move("e6 d5")); // 7.    Qxa8    Qe6
    ASSERT_TRUE(board.make_move("a8 d5"));
    ASSERT_TRUE(board.make_move("b8 c6")); // 8.    Qxd5    Nc6
    ASSERT_TRUE(board.make_move("d5 c6"));
    ASSERT_TRUE(board.make_move("c8 d7")); // 9.    Qxc6+   Bd7
    ASSERT_TRUE(board.make_move("c6 b7"));
    ASSERT_TRUE(board.make_move("d7 c6")); // 10.   Qb7     Bc6
    ASSERT_TRUE(board.make_move("b7 c6"));
    ASSERT_TRUE(board.make_move("e8 e7")); // 11.   Qxc6+   Ke7
    ASSERT_TRUE(board.make_move("c6 c7"));
    ASSERT_TRUE(board.make_move("e7 e8")); // 12.   Qxc7+   Ke8
    ASSERT_TRUE(board.make_move("c7 a7"));
    ASSERT_TRUE(board.make_move("e8 d8")); // 13.   Qxa7    Kd8
    ASSERT_TRUE(board.make_move("a7 f7"));
    ASSERT_TRUE(board.make_move("f8 e7")); // 14.   Qxf7    Be7
    ASSERT_TRUE(board.make_move("f7 g7"));
    ASSERT_TRUE(board.make_move("h8 f8")); // 15.   Qxg7    Rf8
    ASSERT_TRUE(board.make_move("g7 h7"));
    ASSERT_TRUE(board.make_move("f8 f7")); // 16.   Qxh7    Rf7
    ASSERT_TRUE(board.make_move("h7 f7"));
    ASSERT_TRUE(board.make_move("d8 c8")); // 17.   Qxf7    Kc8
    ASSERT_TRUE(board.make_move("f7 e7"));
    ASSERT_TRUE(board.make_move("c8 b8")); // 18.   Qxe7    Kb8
    ASSERT_TRUE(board.make_move("f1 a6"));
    ASSERT_TRUE(board.make_move("b8 a8")); // 19.   Ba6     Ka8
    ASSERT_TRUE(board.make_move("e7 c7"));
    std::cout << board.stringify() << std::endl; // 20.   Qc7
    ASSERT_FALSE(board.is_ongoing());
    ASSERT_EQ(board.who_won(), 0);               // 1/2-1/2
    ASSERT_EQ(board.get_status(), Game_status::STALEMATE);
}

TEST(BoardLogicTest, NoDiscoveredSelfCheckTest) {
    std::string str = "....k..."
                      "........"
                      "....r..."
                      "........"
                      "........"
                      "....B..."
                      "........"
                      "....K...";
    Board board(str);
    ASSERT_FALSE(board.make_move("e3 g5")); // 1.   Bg5 <- is not allowed because of the pin by the black rook
    std::cout << board.stringify() << std::endl;
    ASSERT_EQ(board.get_status(), Game_status::ONGOING);
}

TEST(BoardLogicTest, SmotheredMateTest) {
    std::string str = "...rkr.."
                      "...ppp.."
                      "........"
                      ".....N.."
                      "........"
                      "........"
                      "........"
                      "....K...";
    Board board(str);
    ASSERT_TRUE(board.make_move("f5 g7")); // 1.    Ng7#
    std::cout << board.stringify() << std::endl;
    ASSERT_FALSE(board.is_ongoing());
    ASSERT_EQ(board.who_won(), 1);
    ASSERT_EQ(board.get_status(), Game_status::CHECKMATE);
}

TEST(BoardLogicTest, WhiteShortCastlingTest) {
    std::string str = "...rkr.."
                      "...ppp.."
                      "........"
                      "........"
                      "........"
                      "........"
                      "........"
                      "R...K..R";
    Board board(str);
    ASSERT_TRUE(board.make_move("e1 g1")); // 1.    O-O
    std::cout << board.stringify() << std::endl;
    ASSERT_EQ(board.get_status(), Game_status::ONGOING);
}

TEST(BoardLogicTest, WhiteLongCastlingTest) {
    std::string str = "...rkr.."
                      "...ppp.."
                      "........"
                      "........"
                      "........"
                      "........"
                      "........"
                      "R...K..R";
    Board board(str);
    ASSERT_TRUE(board.make_move("e1 c1")); // 1.    O-O-O
    std::cout << board.stringify() << std::endl;
    ASSERT_EQ(board.get_status(), Game_status::ONGOING);
}

TEST(BoardLogicTest, BlackShortCastlingTest) {
    std::string str = "r...k..r"
                      "...ppp.."
                      "........"
                      "........"
                      "........"
                      "........"
                      "........"
                      "R...K..R";
    Board board(str);
    ASSERT_TRUE(board.make_move("e1 d1"));
    ASSERT_TRUE(board.make_move("e8 g8")); // 1.    Kd1     O-O
    std::cout << board.stringify() << std::endl;
    ASSERT_EQ(board.get_status(), Game_status::ONGOING);
}

TEST(BoardLogicTest, BlackLongCastlingTest) {
    std::string str = "r...k..r"
                      "...ppp.."
                      "........"
                      "........"
                      "........"
                      "........"
                      "........"
                      "R...K..R";
    Board board(str);
    ASSERT_TRUE(board.make_move("e1 d1"));
    ASSERT_TRUE(board.make_move("e8 c8")); // 1.    Kd1     O-O-O
    std::cout << board.stringify() << std::endl;
    ASSERT_EQ(board.get_status(), Game_status::ONGOING);
}

TEST(BoardLogicTest, InvalidShortCastlingTest) {
    std::string str = "r...k..r"
                      "...ppp.."
                      "........"
                      "........"
                      "...b...."
                      "........"
                      "........"
                      "R...K..R";
    Board board(str);
    ASSERT_FALSE(board.make_move("e1 g1")); // 1.   O-O <- is not allowed because the black bishop hits g1
    std::cout << board.stringify() << std::endl;
    ASSERT_EQ(board.get_status(), Game_status::ONGOING);
}

TEST(BoardLogicTest, InvalidLongCastlingTest) {
    std::string str = "r...k..r"
                      "...ppp.."
                      "........"
                      "........"
                      "......b."
                      "........"
                      "........"
                      "R...K..R";
    Board board(str);
    ASSERT_FALSE(board.make_move("e1 c1")); // 1.   O-O-O <- is not allowed because the black bishop hits d1
    std::cout << board.stringify() << std::endl;
    ASSERT_EQ(board.get_status(), Game_status::ONGOING);
}

TEST(BoardLogicTest, ThreefoldRepetitionTest) {
    std::string str = "r...k..r"
                      "...ppp.."
                      "........"
                      "........"
                      ".....b.."
                      "........"
                      "........"
                      "R...K..R";
    Board board(str);
    ASSERT_TRUE(board.make_move("a1 c1"));
    ASSERT_TRUE(board.make_move("a8 c8"));
    ASSERT_TRUE(board.make_move("c1 a1"));
    ASSERT_TRUE(board.make_move("c8 a8")); // first occurrence (because castling rights changed)
    ASSERT_TRUE(board.make_move("a1 c1"));
    ASSERT_TRUE(board.make_move("a8 c8"));
    ASSERT_TRUE(board.make_move("c1 a1"));
    ASSERT_TRUE(board.make_move("c8 a8")); // second occurrence
    ASSERT_TRUE(board.make_move("a1 c1"));
    ASSERT_TRUE(board.make_move("a8 c8"));
    ASSERT_TRUE(board.make_move("c1 a1"));
    ASSERT_TRUE(board.make_move("c8 a8")); // third occurrence, draw
    std::cout << board.stringify() << std::endl;
    ASSERT_FALSE(board.is_ongoing());
    ASSERT_EQ(board.who_won(), 0);
    ASSERT_EQ(board.get_status(), Game_status::THREEFOLD_REPETITION);
}

TEST(BoardLogicTest, FiftyMoveRuleTest) {
    std::string str = "r...k..r"
                      "...ppp.."
                      "........"
                      "........"
                      ".....b.."
                      "........"
                      "........"
                      "R...K..R";
    Board board(str);
    ASSERT_TRUE(board.make_move("a1 a4"));
    ASSERT_TRUE(board.make_move("a8 d8"));
    ASSERT_TRUE(board.make_move("a4 f4")); // takes bishop, counter reset
    ASSERT_TRUE(board.make_move("h8 f8")); // beginning of first move (by black)
    std::string cur = "f4";
    std::vector<std::string> v = {"e4", "d4", "c4", "b4", "a4",
                                  "a6", "b6", "c6", "d6", "e6", "f6", "g6", "h6",
                                  "h5", "g5", "f5", "e5", "d5", "c5", "b5", "a5",
                                  "a4", "b4", "c4", "d4", "e4", "f4", "g4", "h4",
                                  "h3", "g3", "f3", "e3", "d3", "c3", "b3", "a3",
                                  "a2", "b2", "c2", "d2", "e2", "f2", "g2", "h2",
                                  "a2", "a1", "b1", "c1"};
    std::string next;
    std::string move;
    bool flag = true;
    for (int _ = 0; _ < 49; _++) {
        next = v[_];
        move = cur;
        move += " ";
        move += next;
        ASSERT_TRUE(board.make_move(move));
        if (flag) {
            ASSERT_TRUE(board.make_move("f8 h8"));
            flag = false;
        } else {
            ASSERT_TRUE(board.make_move("h8 f8"));
            flag = true;
        }
        cur = next;
    }
    ASSERT_TRUE(board.is_ongoing());
    ASSERT_TRUE(board.make_move("c1 d1")); // end of 50-th move (by white)
    std::cout << board.stringify() << std::endl;
    ASSERT_FALSE(board.is_ongoing());
    ASSERT_EQ(board.who_won(), 0);
    ASSERT_EQ(board.get_status(), Game_status::FIFTY_MOVE_RULE);
}

TEST(BoardLogicTest, PromotionTest) {
    std::string str = ".......k"
                      "..P....."
                      "........"
                      "........"
                      "........"
                      "........"
                      "........"
                      "....K...";
    Board board(str);
    ASSERT_FALSE(board.make_move("c7 c8"));       // 1.   c8 <- not allowed without promotion
    ASSERT_TRUE(board.make_move("c7 c8 =Rook"));  // 1.   c8=R+
    std::cout << board.stringify() << std::endl;
    ASSERT_EQ(board.get_status(), Game_status::ONGOING);
}

TEST(BoardLogicTest, InsufficientMaterialTest) {
    std::string str = ".......k"
                      "..p....."
                      "....N..."
                      "........"
                      "........"
                      "........"
                      "........"
                      "....K...";
    Board board(str);
    ASSERT_TRUE(board.make_move("e6 c7"));
    std::cout << board.stringify() << std::endl;
    ASSERT_FALSE(board.is_ongoing());
    ASSERT_EQ(board.who_won(), 0);
    ASSERT_EQ(board.get_status(), Game_status::INSUFFICIENT_MATERIAL);
}

TEST(GameLogicTest, TimeoutTest) {
    Game game(1, 2, 3, 1);
    ASSERT_TRUE(game.handle_input(1, "e2 e4"));
    std::this_thread::sleep_for(std::chrono::seconds(4));
    game.update_clock();
    std::cout << game.get_board() << std::endl;
    ASSERT_EQ(game.who_won(), 1);
    ASSERT_EQ(game.get_status(), Game_status::TIMEOUT);
}

TEST(GameLogicTest, TimeoutInsufficientMaterialTest) {
    Game game(1, 2, 3, 0);
    ASSERT_TRUE(game.handle_input(1, "e2 e4"));
    ASSERT_TRUE(game.handle_input(2, "e7 e5")); // 1.    e4      e5
    ASSERT_TRUE(game.handle_input(1, "d1 h5"));
    ASSERT_TRUE(game.handle_input(2, "d7 d5")); // 2.    Qh5     d5
    ASSERT_TRUE(game.handle_input(1, "h5 e5"));
    ASSERT_TRUE(game.handle_input(2, "d8 e7")); // 3.    Qxe5+   Qe7
    ASSERT_TRUE(game.handle_input(1, "e5 d5"));
    ASSERT_TRUE(game.handle_input(2, "g8 f6")); // 4.    Qxd5    Nf6
    ASSERT_TRUE(game.handle_input(1, "d5 b7"));
    ASSERT_TRUE(game.handle_input(2, "f6 d5")); // 5.    Qxb7    Nd5
    ASSERT_TRUE(game.handle_input(1, "b7 d5"));
    ASSERT_TRUE(game.handle_input(2, "e7 e6")); // 6.    Qxd5    Qe6
    ASSERT_TRUE(game.handle_input(1, "d5 a8"));
    ASSERT_TRUE(game.handle_input(2, "e6 d5")); // 7.    Qxa8    Qe6
    ASSERT_TRUE(game.handle_input(1, "a8 d5"));
    ASSERT_TRUE(game.handle_input(2, "b8 c6")); // 8.    Qxd5    Nc6
    ASSERT_TRUE(game.handle_input(1, "d5 c6"));
    ASSERT_TRUE(game.handle_input(2, "c8 d7")); // 9.    Qxc6+   Bd7
    ASSERT_TRUE(game.handle_input(1, "c6 b7"));
    ASSERT_TRUE(game.handle_input(2, "d7 c6")); // 10.   Qb7     Bc6
    ASSERT_TRUE(game.handle_input(1, "b7 c6"));
    ASSERT_TRUE(game.handle_input(2, "e8 e7")); // 11.   Qxc6+   Ke7
    ASSERT_TRUE(game.handle_input(1, "c6 c7"));
    ASSERT_TRUE(game.handle_input(2, "e7 e8")); // 12.   Qxc7+   Ke8
    ASSERT_TRUE(game.handle_input(1, "c7 a7"));
    ASSERT_TRUE(game.handle_input(2, "e8 d8")); // 13.   Qxa7    Kd8
    ASSERT_TRUE(game.handle_input(1, "a7 f7"));
    ASSERT_TRUE(game.handle_input(2, "f8 e7")); // 14.   Qxf7    Be7
    ASSERT_TRUE(game.handle_input(1, "f7 g7"));
    ASSERT_TRUE(game.handle_input(2, "h8 f8")); // 15.   Qxg7    Rf8
    ASSERT_TRUE(game.handle_input(1, "g7 h7"));
    ASSERT_TRUE(game.handle_input(2, "f8 f7")); // 16.   Qxh7    Rf7
    ASSERT_TRUE(game.handle_input(1, "h7 f7"));
    ASSERT_TRUE(game.handle_input(2, "d8 c8")); // 17.   Qxf7    Kc8
    ASSERT_TRUE(game.handle_input(1, "f7 e7"));
    ASSERT_TRUE(game.handle_input(2, "c8 b8")); // 18.   Qxe7    Kb8
    ASSERT_TRUE(game.handle_input(1, "f1 a6"));
    ASSERT_TRUE(game.handle_input(2, "b8 a8")); // 19.   Ba6     Ka8
    std::this_thread::sleep_for(std::chrono::seconds(4));
    game.update_clock();
    std::cout << game.get_board() << std::endl;
    ASSERT_EQ(game.who_won(), 0);
    ASSERT_EQ(game.get_status(), Game_status::TIMEOUT_VS_INSUFFICIENT_MATERIAL);
}

TEST(GameLogicTest, IncrementTest) {
    Game game(1, 2, 3, 1);
    ASSERT_TRUE(game.handle_input(1, "e2 e4"));
    ASSERT_TRUE(game.handle_input(2, "e7 e5"));
    ASSERT_TRUE(game.handle_input(1, "d2 d4"));
    ASSERT_TRUE(game.handle_input(2, "d7 d5"));
    std::this_thread::sleep_for(std::chrono::seconds(4));
    game.update_clock();
    std::cout << game.get_board() << std::endl;
    ASSERT_EQ(game.who_won(), 0);
    ASSERT_EQ(game.get_status(), Game_status::ONGOING);
}
