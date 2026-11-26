#include "OthelloGame.h"
#include <sstream>

using namespace std;

OthelloGame::OthelloGame() {
    resetBoard();
}

void OthelloGame::resetBoard() {
    // 1. 先把所有格子都设为空位 '.'
    for (int r = 0; r < BOARD_SIZE; ++r) {
        for (int c = 0; c < BOARD_SIZE; ++c) {
            board[r][c] = EMPTY;
        }
    }

    // 2. 在 6x6 棋盘的正中央 4 格交叉放置 2 黑 2 白
    //    对应坐标：(C,3)=O, (C,4)=X, (D,3)=X, (D,4)=O
    int mid = BOARD_SIZE / 2;
    board[mid - 1][mid - 1] = COMPUTER;
    board[mid - 1][mid]     = PLAYER;
    board[mid][mid - 1]     = PLAYER;
    board[mid][mid]         = COMPUTER;
}

char OthelloGame::getCell(int row, int col) const {
    if (row < 0 || row >= BOARD_SIZE || col < 0 || col >= BOARD_SIZE) {
        return EMPTY;
    }
    return board[row][col];
}

int OthelloGame::countPieces(char player) const {
    int count = 0;
    for (int r = 0; r < BOARD_SIZE; ++r) {
        for (int c = 0; c < BOARD_SIZE; ++c) {
            if (board[r][c] == player) {
                ++count;
            }
        }
    }
    return count;
}

string OthelloGame::toJson() const {
    ostringstream oss;
    oss << "{";
    oss << "\"stage\":2,";
    oss << "\"boardSize\":" << BOARD_SIZE << ",";

    // 行首字母 A ~ F
    oss << "\"rowLabels\":[";
    for (int r = 0; r < BOARD_SIZE; ++r) {
        if (r > 0) oss << ",";
        oss << "\"" << static_cast<char>('A' + r) << "\"";
    }
    oss << "],";

    // 列首数字 1 ~ 6
    oss << "\"colLabels\":[";
    for (int c = 0; c < BOARD_SIZE; ++c) {
        if (c > 0) oss << ",";
        oss << (c + 1);
    }
    oss << "],";

    // 6x6 棋盘二维数组
    oss << "\"board\":[";
    for (int r = 0; r < BOARD_SIZE; ++r) {
        if (r > 0) oss << ",";
        oss << "[";
        for (int c = 0; c < BOARD_SIZE; ++c) {
            if (c > 0) oss << ",";
            oss << "\"" << board[r][c] << "\"";
        }
        oss << "]";
    }
    oss << "],";

    // 当前双方棋子数
    oss << "\"playerCount\":" << countPieces(PLAYER) << ",";
    oss << "\"computerCount\":" << countPieces(COMPUTER) << ",";
    oss << "\"message\":\"阶段 2：6x6 棋盘已绘制完成（行首 A-F，列首 1-6）\"";
    oss << "}";
    return oss.str();
}
