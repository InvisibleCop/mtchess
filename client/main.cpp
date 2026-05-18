#include <QApplication>
#include <iostream>
#include <QMainWindow>
#include "chessboard.hpp"
#include "network_client.hpp"

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);
    auto* window = new QMainWindow;
    auto* client = new NetworkClient();
    auto* chessboard = new Chessboard(client, window);
    client -> set_board(chessboard);
    window -> setCentralWidget(chessboard);
    window -> show();
    return QApplication::exec();
}
